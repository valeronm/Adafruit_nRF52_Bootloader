#include "steps.h"

bool board_is_holyiot(struct board_id id, uint32_t relocator_addr) {
  return id.mbr_crc == MBR_2_3_0_CRC32 && id.part == NRF52840_PART && id.nrffw1 == MBR_PARAMS_ADDR &&
         (id.nrffw0 == NORDIC_BOOTLOADER_ADDR || id.nrffw0 == relocator_addr);
}

enum install_step install_next(struct install_state s) {
  if (s.committed) {
    return INSTALL_DONE;
  }
  if (!s.staged_sd) {
    return INSTALL_STAGE_SD;
  }
  if (!s.relocator) {
    return INSTALL_WRITE_RELOCATOR;
  }
  return INSTALL_COMMIT;
}

enum relocate_step relocate_next(struct relocate_state s) {
  if (!s.sd) {
    return s.staged_sd ? RELOCATE_COPY_SD : RELOCATE_STUCK;
  }
  if (!s.fork) {
    return RELOCATE_WRITE_FORK;
  }
  if (!s.settings_blank) {
    return RELOCATE_ERASE_SETTINGS;
  }
  if (!s.rescue) {
    return RELOCATE_WRITE_RESCUE;
  }
  return RELOCATE_ERASE_UICR;
}

enum uicr_step uicr_next(uint32_t nrffw0, uint32_t nrffw1, uint32_t fork_addr) {
  if (nrffw1 == UICR_BLANK) {
    return nrffw0 == UICR_BLANK ? UICR_WRITE_NRFFW1 : UICR_STUCK;
  }
  if (nrffw1 != MBR_PARAMS_ADDR) {
    return UICR_STUCK;
  }
  if (nrffw0 == UICR_BLANK) {
    return UICR_WRITE_NRFFW0;
  }
  return nrffw0 == fork_addr ? UICR_DONE : UICR_STUCK;
}
