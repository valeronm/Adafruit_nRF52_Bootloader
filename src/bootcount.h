#ifndef BOOTCOUNT_H
#define BOOTCOUNT_H

#include <stdbool.h>
#include <stdint.h>

/* The starts in a row the app did not clear before the bootloader waits in DFU instead. */
#define BOOTCOUNT_LIMIT   3

#define BOOTCOUNT_CLEARED 0x00000000u

struct bootcount {
  uint32_t kept;
  bool     give_up;
};

/* Counts this start from the word the last one kept; a word it did not write is a first start.
 * Giving up clears the count. */
struct bootcount bootcount_next(uint32_t kept);

#endif
