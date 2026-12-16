#include "finish.h"

#include "nrf.h"

#include "hw.h"
#include "payload_fork.h"
#include "steps.h"

_Static_assert(PAYLOAD_FORK_NRFFW1 == MBR_PARAMS_ADDR,
               "the fork image's NRFFW1 differs from the one finish_uicr writes");

// The fork's DFU_MAGIC_UF2_RESET: the fork waits in DFU instead of starting the rescue program as an app.
#define FORK_UF2_DFU 0x57u

void finish_uicr(uint32_t fork_addr) {
  for (;;) {
    switch (uicr_next(NRF_UICR->NRFFW[0], NRF_UICR->NRFFW[1], fork_addr)) {
      case UICR_WRITE_NRFFW1:
        if (!uicr_write(&NRF_UICR->NRFFW[1], MBR_PARAMS_ADDR)) {
          hw_fail(true);
        }
        break;
      case UICR_WRITE_NRFFW0:
        if (!uicr_write(&NRF_UICR->NRFFW[0], fork_addr)) {
          hw_fail(true);
        }
        break;
      case UICR_DONE:
        NRF_POWER->GPREGRET = FORK_UF2_DFU;
        hw_reboot();
      case UICR_STUCK:
        hw_fail(true);
    }
    hw_step_done();
  }
}
