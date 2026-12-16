#include "finish.h"
#include "hw.h"
#include "payload_fork.h"

int main(void) {
  hw_init(1);
  finish_uicr(PAYLOAD_FORK_ADDR);
}
