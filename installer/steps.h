#ifndef INSTALLER_STEPS_H
#define INSTALLER_STEPS_H

#include <stdbool.h>
#include <stdint.h>

#define UICR_BLANK             0xFFFFFFFFu
#define NORDIC_BOOTLOADER_ADDR 0x000E0000u
#define MBR_PARAMS_ADDR        0x000FE000u
// CRC-32 of the MBR 2.3.0 page as SDK 15.0 ships it.
#define MBR_2_3_0_CRC32        0xA43DD20Eu
#define NRF52840_PART          0x00052840u

struct board_id {
  uint32_t mbr_crc;
  uint32_t part;
  uint32_t nrffw0;
  uint32_t nrffw1;
};

bool board_is_holyiot(struct board_id id, uint32_t relocator_addr);

enum install_step { INSTALL_STAGE_SD, INSTALL_WRITE_RELOCATOR, INSTALL_COMMIT, INSTALL_DONE };

struct install_state {
  bool staged_sd;
  bool relocator;
  bool committed;
};

enum install_step install_next(struct install_state s);

enum relocate_step {
  RELOCATE_COPY_SD,
  RELOCATE_WRITE_FORK,
  RELOCATE_ERASE_SETTINGS,
  RELOCATE_WRITE_RESCUE,
  RELOCATE_ERASE_UICR,
  RELOCATE_STUCK,
};

struct relocate_state {
  bool staged_sd;
  bool sd;
  bool fork;
  bool settings_blank;
  bool rescue;
};

enum relocate_step relocate_next(struct relocate_state s);

enum uicr_step { UICR_WRITE_NRFFW1, UICR_WRITE_NRFFW0, UICR_DONE, UICR_STUCK };

enum uicr_step uicr_next(uint32_t nrffw0, uint32_t nrffw1, uint32_t fork_addr);

#endif
