#include <stdint.h>
#include <string.h>

extern uint32_t _data_start, _data_end, _data_load, _bss_start, _bss_end, _stack_top;

int main(void);

void reset_handler(void) {
  memcpy(&_data_start, &_data_load, (size_t) ((uintptr_t) &_data_end - (uintptr_t) &_data_start));
  memset(&_bss_start, 0, (size_t) ((uintptr_t) &_bss_end - (uintptr_t) &_bss_start));
  main();
  for (;;) {
  }
}

// No interrupts are enabled; a fault spins until the watchdog reruns the program.
static void fault_handler(void) {
  for (;;) {
  }
}

__attribute__((used, section(".vectors"))) static const uintptr_t vectors[16] = {
  (uintptr_t) &_stack_top, (uintptr_t) reset_handler,
  (uintptr_t) fault_handler, (uintptr_t) fault_handler, (uintptr_t) fault_handler, (uintptr_t) fault_handler,
  (uintptr_t) fault_handler, 0, 0, 0, 0,
  (uintptr_t) fault_handler, (uintptr_t) fault_handler, 0,
  (uintptr_t) fault_handler, (uintptr_t) fault_handler,
};
