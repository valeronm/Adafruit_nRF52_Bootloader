#include "nrf.h"

#include "hw.h"
#include "payload_relocator.h"
#include "payload_sd.h"
#include "steps.h"

// Cleared to give up: Nordic's bootloader checks the app's CRC on every reset and waits for an upload when it fails.
__attribute__((used, section(".marker"))) static const volatile uint32_t image_marker = 0xFFFFFFFFu;

__attribute__((noreturn)) static void give_up(void) {
  flash_write_word((uint32_t) &image_marker, 0);
  hw_fail(false);
}

// A fault that recurs on every start would otherwise rerun the installer from Nordic's bootloader forever.
void fault_handler(void) {
  give_up();
}

static struct board_id read_board(void) {
  return (struct board_id) {
    .mbr_crc = region_crc(0, PAGE_SIZE),
    .part = NRF_FICR->INFO.PART,
    .nrffw0 = NRF_UICR->NRFFW[0],
    .nrffw1 = NRF_UICR->NRFFW[1],
  };
}

_Static_assert((PAYLOAD_RELOCATOR_ADDR & ~NORDIC_BOOTLOADER_ADDR) == 0, "committing must only clear NRFFW0 bits");

static struct install_state read_state(void) {
  return (struct install_state) {
    .staged_sd = region_crc(STAGING_ADDR, PAYLOAD_SD_SIZE) == PAYLOAD_SD_CRC32,
    .relocator = region_crc(PAYLOAD_RELOCATOR_ADDR, PAYLOAD_RELOCATOR_SIZE) == PAYLOAD_RELOCATOR_CRC32,
    .committed = NRF_UICR->NRFFW[0] == PAYLOAD_RELOCATOR_ADDR,
  };
}

int main(void) {
  hw_init(4);
  if (!board_is_holyiot(read_board(), PAYLOAD_RELOCATOR_ADDR)) {
    give_up();
  }
  for (;;) {
    bool ok = true;
    switch (install_next(read_state())) {
      case INSTALL_STAGE_SD:
        ok = flash_copy(STAGING_ADDR, payload_sd, PAYLOAD_SD_SIZE, PAYLOAD_SD_CRC32);
        break;
      case INSTALL_WRITE_RELOCATOR:
        ok = flash_copy(PAYLOAD_RELOCATOR_ADDR, payload_relocator, PAYLOAD_RELOCATOR_SIZE, PAYLOAD_RELOCATOR_CRC32);
        break;
      case INSTALL_COMMIT:
        ok = uicr_write(&NRF_UICR->NRFFW[0], PAYLOAD_RELOCATOR_ADDR);
        break;
      case INSTALL_DONE:
        hw_reboot();
    }
    if (!ok) {
      give_up();
    }
    hw_step_done();
  }
}
