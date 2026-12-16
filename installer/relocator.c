#include "nrf.h"

#include "finish.h"
#include "hw.h"
#include "payload_fork.h"
#include "payload_rescue.h"
#include "payload_sd.h"
#include "steps.h"

// A fault spins until the watchdog reruns the program.
void fault_handler(void) {
  for (;;) {
  }
}

static struct relocate_state read_state(void) {
  return (struct relocate_state) {
    .staged_sd = region_crc(STAGING_ADDR, PAYLOAD_SD_SIZE) == PAYLOAD_SD_CRC32,
    .sd = region_crc(PAYLOAD_SD_ADDR, PAYLOAD_SD_SIZE) == PAYLOAD_SD_CRC32,
    .fork = region_crc(PAYLOAD_FORK_ADDR, PAYLOAD_FORK_SIZE) == PAYLOAD_FORK_CRC32,
    .settings_blank = region_blank(SETTINGS_PAGE, PAGE_SIZE),
    .rescue = region_crc(PAYLOAD_RESCUE_ADDR, PAYLOAD_RESCUE_SIZE) == PAYLOAD_RESCUE_CRC32,
  };
}

int main(void) {
  hw_init(1);
  for (;;) {
    bool ok = true;
    switch (relocate_next(read_state())) {
      case RELOCATE_COPY_SD:
        ok = flash_copy(PAYLOAD_SD_ADDR, (const uint8_t *) STAGING_ADDR, PAYLOAD_SD_SIZE, PAYLOAD_SD_CRC32);
        break;
      case RELOCATE_WRITE_FORK:
        ok = flash_copy(PAYLOAD_FORK_ADDR, payload_fork, PAYLOAD_FORK_SIZE, PAYLOAD_FORK_CRC32);
        break;
      case RELOCATE_ERASE_SETTINGS:
        ok = flash_erase_blank(SETTINGS_PAGE);
        break;
      case RELOCATE_WRITE_RESCUE:
        ok = flash_copy(PAYLOAD_RESCUE_ADDR, payload_rescue, PAYLOAD_RESCUE_SIZE, PAYLOAD_RESCUE_CRC32);
        break;
      case RELOCATE_ERASE_UICR:
        uicr_erase();
        hw_step_done();
        finish_uicr(PAYLOAD_FORK_ADDR);
      case RELOCATE_STUCK:
        ok = false;
        break;
    }
    if (!ok) {
      hw_fail(true);
    }
    hw_step_done();
  }
}
