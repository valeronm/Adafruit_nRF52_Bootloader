#include "finish.h"
#include "hw.h"
#include "payload_fork.h"

// A fault spins until the watchdog reruns the program.
void fault_handler(void) {
  for (;;) {
  }
}

int main(void) {
  hw_init(1);
  finish_uicr(PAYLOAD_FORK_ADDR);
}
