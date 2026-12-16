/* No test framework here: cc -std=c11 -I installer test/unit/test_installer.c installer/crc32.c installer/steps.c && ./a.out */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crc32.h"
#include "steps.h"

static int failures;

#define CHECK(cond)                                                   \
  do {                                                                \
    if (!(cond)) {                                                    \
      printf("%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); \
      failures++;                                                     \
    }                                                                 \
  } while (0)

#define RELOCATOR 0x000C0000u
#define FORK      0x000F4000u

static void crc32_matches_zlib(void) {
  const uint8_t *check = (const uint8_t *) "123456789";
  CHECK(crc32_update(0, check, 9) == 0xCBF43926u);
  CHECK(crc32_update(0, check, 0) == 0);
}

static void crc32_chains(void) {
  const uint8_t *check = (const uint8_t *) "123456789";
  CHECK(crc32_update(crc32_update(0, check, 4), check + 4, 5) == 0xCBF43926u);
}

static struct board_id holyiot(void) {
  return (struct board_id) {MBR_2_3_0_CRC32, NRF52840_PART, NORDIC_BOOTLOADER_ADDR, MBR_PARAMS_ADDR};
}

static void the_holyiot_under_nordic_or_committed_passes(void) {
  struct board_id id = holyiot();
  CHECK(board_is_holyiot(id, RELOCATOR));
  id.nrffw0 = RELOCATOR;
  CHECK(board_is_holyiot(id, RELOCATOR));
}

static void any_other_board_is_refused(void) {
  struct board_id id = holyiot();
  id.mbr_crc ^= 1;
  CHECK(!board_is_holyiot(id, RELOCATOR));
  id = holyiot();
  id.part = 0x52833;
  CHECK(!board_is_holyiot(id, RELOCATOR));
  id = holyiot();
  id.nrffw0 = UICR_BLANK;
  CHECK(!board_is_holyiot(id, RELOCATOR));
  id.nrffw0 = FORK;
  CHECK(!board_is_holyiot(id, RELOCATOR));
  id = holyiot();
  id.nrffw1 = UICR_BLANK;
  CHECK(!board_is_holyiot(id, RELOCATOR));
}

static void the_installer_walks_its_steps_in_order(void) {
  CHECK(install_next((struct install_state) {false, false, false}) == INSTALL_STAGE_SD);
  CHECK(install_next((struct install_state) {false, true, false}) == INSTALL_STAGE_SD);
  CHECK(install_next((struct install_state) {true, false, false}) == INSTALL_WRITE_RELOCATOR);
  CHECK(install_next((struct install_state) {true, true, false}) == INSTALL_COMMIT);
}

static void a_committed_installer_only_resets(void) {
  for (int staged = 0; staged < 2; staged++) {
    for (int relocator = 0; relocator < 2; relocator++) {
      CHECK(install_next((struct install_state) {staged, relocator, true}) == INSTALL_DONE);
    }
  }
}

static void the_relocator_walks_its_steps_in_order(void) {
  CHECK(relocate_next((struct relocate_state) {true, false, false, false, false}) == RELOCATE_COPY_SD);
  CHECK(relocate_next((struct relocate_state) {true, true, false, false, false}) == RELOCATE_WRITE_FORK);
  CHECK(relocate_next((struct relocate_state) {true, true, true, false, false}) == RELOCATE_ERASE_SETTINGS);
  CHECK(relocate_next((struct relocate_state) {true, true, true, true, false}) == RELOCATE_WRITE_RESCUE);
  CHECK(relocate_next((struct relocate_state) {true, true, true, true, true}) == RELOCATE_ERASE_UICR);
}

static void a_softdevice_in_place_needs_no_staged_copy(void) {
  CHECK(relocate_next((struct relocate_state) {false, true, false, false, false}) == RELOCATE_WRITE_FORK);
  CHECK(relocate_next((struct relocate_state) {false, true, true, true, true}) == RELOCATE_ERASE_UICR);
}

static void no_softdevice_anywhere_is_stuck(void) {
  CHECK(relocate_next((struct relocate_state) {false, false, true, true, true}) == RELOCATE_STUCK);
}

static void the_uicr_rewrite_takes_nrffw1_first(void) {
  CHECK(uicr_next(UICR_BLANK, UICR_BLANK, FORK) == UICR_WRITE_NRFFW1);
  CHECK(uicr_next(UICR_BLANK, MBR_PARAMS_ADDR, FORK) == UICR_WRITE_NRFFW0);
  CHECK(uicr_next(FORK, MBR_PARAMS_ADDR, FORK) == UICR_DONE);
}

static void a_uicr_the_installer_never_writes_is_stuck(void) {
  CHECK(uicr_next(FORK, UICR_BLANK, FORK) == UICR_STUCK);
  CHECK(uicr_next(RELOCATOR, MBR_PARAMS_ADDR, FORK) == UICR_STUCK);
  CHECK(uicr_next(NORDIC_BOOTLOADER_ADDR, MBR_PARAMS_ADDR, FORK) == UICR_STUCK);
  CHECK(uicr_next(UICR_BLANK, 0x000FF000u, FORK) == UICR_STUCK);
}

int main(void) {
  crc32_matches_zlib();
  crc32_chains();
  the_holyiot_under_nordic_or_committed_passes();
  any_other_board_is_refused();
  the_installer_walks_its_steps_in_order();
  a_committed_installer_only_resets();
  the_relocator_walks_its_steps_in_order();
  a_softdevice_in_place_needs_no_staged_copy();
  no_softdevice_anywhere_is_stuck();
  the_uicr_rewrite_takes_nrffw1_first();
  a_uicr_the_installer_never_writes_is_stuck();
  if (failures) {
    printf("%d failed\n", failures);
  }
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
