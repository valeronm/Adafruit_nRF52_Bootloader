set(INSTALLER_DIR ${CMAKE_CURRENT_LIST_DIR})
set(PAYLOAD_PY ${INSTALLER_DIR}/payload.py)
set(FORK_START 0xF4000)
set(MBR_PARAMS 0xFE000)
set(SD_START 0x1000)
set(SD_END 0x26000)
set(STAGING_START 0x80000)
set(SETTINGS_PAGE 0xFF000)
set(RESCUE_START 0x26000)
set(RELOCATOR_START 0xC0000)
# Nordic's bootloader write-locks its own flash while the installer runs.
set(NORDIC_BOOTLOADER_START 0xE0000)
# Nordic's bootloader loads apps from here.
set(INSTALLER_START 0x1000)
# The installer must end below the staging area it writes.
math(EXPR INSTALLER_LENGTH "${STAGING_START} - ${INSTALLER_START}" OUTPUT_FORMAT HEXADECIMAL)
math(EXPR RELOCATOR_LENGTH "${NORDIC_BOOTLOADER_START} - ${RELOCATOR_START}" OUTPUT_FORMAT HEXADECIMAL)

# payload(<name> <hex> <outdir> <start> [END <end>] [IGNORE_BELOW <addr>] [UICR <nrffw0> <nrffw1>])
function(payload name hex outdir start)
  cmake_parse_arguments(P "" "END;IGNORE_BELOW" "UICR" ${ARGN})
  set(extra)
  if (P_END)
    list(APPEND extra --end ${P_END})
  endif ()
  if (P_IGNORE_BELOW)
    list(APPEND extra --ignore-below ${P_IGNORE_BELOW})
  endif ()
  if (P_UICR)
    list(APPEND extra --uicr ${P_UICR})
  endif ()
  add_custom_command(
    OUTPUT ${outdir}/payload_${name}.bin ${outdir}/payload_${name}.S ${outdir}/payload_${name}.h
    COMMAND ${CMAKE_COMMAND} -E make_directory ${outdir}
    COMMAND ${Python_EXECUTABLE} ${PAYLOAD_PY} ${name} ${hex} ${outdir} --start ${start} ${extra}
    DEPENDS ${hex} ${PAYLOAD_PY}
    VERBATIM)
endfunction()

# installer_program(<target> <origin> <length> <stepping> SOURCES ... INCLUDES ...)
function(installer_program target origin length stepping)
  cmake_parse_arguments(P "" "" "SOURCES;INCLUDES" ${ARGN})
  set(LD ${CMAKE_CURRENT_BINARY_DIR}/${target}.ld)
  set(ORIGIN ${origin})
  set(LENGTH ${length})
  configure_file(${INSTALLER_DIR}/program.ld.in ${LD} @ONLY)
  add_executable(${target}
    ${INSTALLER_DIR}/startup.c ${INSTALLER_DIR}/hw.c ${INSTALLER_DIR}/crc32.c ${INSTALLER_DIR}/steps.c
    ${P_SOURCES})
  target_include_directories(${target} PRIVATE
    ${INSTALLER_DIR} ${P_INCLUDES}
    ${CMAKE_SOURCE_DIR}/src/boards/${BOARD}
    ${CMAKE_SOURCE_DIR}/lib/nrfx/mdk ${CMAKE_SOURCE_DIR}/src/cmsis/include)
  target_compile_definitions(${target} PRIVATE NRF52840_XXAA STEPPING=${stepping}
    STAGING_ADDR=${STAGING_START}u SETTINGS_PAGE=${SETTINGS_PAGE}u)
  target_compile_options(${target} PRIVATE -Os -Wall -Wextra -Werror -Wshadow -Wundef)
  target_link_options(${target} PRIVATE -nostartfiles --specs=nano.specs --specs=nosys.specs
    "LINKER:--script=${LD}" "LINKER:-Map=$<TARGET_FILE:${target}>.map")
  set_target_properties(${target} PROPERTIES LINK_DEPENDS ${LD})
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -Oihex $<TARGET_FILE:${target}> ${CMAKE_CURRENT_BINARY_DIR}/${target}.hex
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/${target}.hex
    VERBATIM)
endfunction()

set(FORK_PAYLOAD_DIR ${CMAKE_CURRENT_BINARY_DIR}/payloads_fork)
payload(fork ${BL_HEX} ${FORK_PAYLOAD_DIR} ${FORK_START} END ${MBR_PARAMS} UICR ${FORK_START} ${MBR_PARAMS})
add_custom_target(fork_payload DEPENDS ${FORK_PAYLOAD_DIR}/payload_fork.h)
add_dependencies(fork_payload bootloader)

set(SD_PAYLOAD_DIR ${CMAKE_CURRENT_BINARY_DIR}/payloads_sd)
payload(sd ${SD_HEX} ${SD_PAYLOAD_DIR} ${SD_START} END ${SD_END} IGNORE_BELOW ${SD_START})
add_custom_target(sd_payload DEPENDS ${SD_PAYLOAD_DIR}/payload_sd.h)

function(installer_set suffix stepping)
  set(dir ${CMAKE_CURRENT_BINARY_DIR}/payloads${suffix})
  installer_program(rescue${suffix} ${RESCUE_START} 0x1000 ${stepping}
    SOURCES ${INSTALLER_DIR}/rescue.c ${INSTALLER_DIR}/finish.c
    INCLUDES ${FORK_PAYLOAD_DIR})
  add_dependencies(rescue${suffix} fork_payload)

  payload(rescue ${CMAKE_CURRENT_BINARY_DIR}/rescue${suffix}.hex ${dir} ${RESCUE_START})

  installer_program(relocator${suffix} ${RELOCATOR_START} ${RELOCATOR_LENGTH} ${stepping}
    SOURCES ${INSTALLER_DIR}/relocator.c ${INSTALLER_DIR}/finish.c
            ${FORK_PAYLOAD_DIR}/payload_fork.S ${dir}/payload_rescue.S
    INCLUDES ${dir} ${FORK_PAYLOAD_DIR} ${SD_PAYLOAD_DIR})
  add_dependencies(relocator${suffix} rescue${suffix} fork_payload sd_payload)

  payload(relocator ${CMAKE_CURRENT_BINARY_DIR}/relocator${suffix}.hex ${dir} ${RELOCATOR_START})
  installer_program(installer${suffix} ${INSTALLER_START} ${INSTALLER_LENGTH} ${stepping}
    SOURCES ${INSTALLER_DIR}/installer.c ${SD_PAYLOAD_DIR}/payload_sd.S ${dir}/payload_relocator.S
    INCLUDES ${dir} ${SD_PAYLOAD_DIR})
  add_dependencies(installer${suffix} relocator${suffix} sd_payload)

  string(REPLACE "_" "-" name_suffix "${suffix}")
  set(uf2 ${CMAKE_CURRENT_BINARY_DIR}/holyiot-installer${name_suffix}.uf2)
  add_custom_command(OUTPUT ${uf2}
    COMMAND ${Python_EXECUTABLE} ${UF2CONV_PY} -f ${UF2_FAMILY_ID_APP} -c -o ${uf2} ${CMAKE_CURRENT_BINARY_DIR}/installer${suffix}.hex
    DEPENDS installer${suffix}
    VERBATIM)
  add_custom_target(installer_uf2${suffix} ALL DEPENDS ${uf2})
endfunction()

installer_set("" 0)
option(INSTALLER_STEPPING "Also build the installer that stops after every step" OFF)
if (INSTALLER_STEPPING)
  installer_set(_stepping 1)
endif ()
