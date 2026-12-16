#include <stdint.h>
#include <string.h>

extern uint32_t _data_start, _data_end, _data_load, _bss_start, _bss_end, _stack_top;

int main(void);
// Each program defines its own, so a missing one fails the link.
void fault_handler(void);

void reset_handler(void) {
  // Whatever started the program may have left an interrupt enabled, and the vector table has no IRQ entries.
  __asm volatile("cpsid i");
  memcpy(&_data_start, &_data_load, (size_t) ((uintptr_t) &_data_end - (uintptr_t) &_data_start));
  memset(&_bss_start, 0, (size_t) ((uintptr_t) &_bss_end - (uintptr_t) &_bss_start));
  main();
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
