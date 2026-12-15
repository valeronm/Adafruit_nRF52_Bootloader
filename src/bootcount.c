#include "bootcount.h"

/* A word this count did not write may hold any bits, so the upper bits mark one it did. */
#define MARK       0xb007c000u
#define MARK_MASK  0xffffff00u
#define COUNT_MASK 0x000000ffu

_Static_assert(BOOTCOUNT_LIMIT <= COUNT_MASK, "the count fits below the mark");
_Static_assert((BOOTCOUNT_CLEARED & MARK_MASK) != MARK, "a cleared word carries no mark");

struct bootcount bootcount_next(uint32_t kept) {
  uint32_t starts = (kept & MARK_MASK) == MARK ? (kept & COUNT_MASK) + 1u : 1u;

  bool give_up = starts >= BOOTCOUNT_LIMIT;

  return (struct bootcount){
    .kept    = give_up ? BOOTCOUNT_CLEARED : MARK | starts,
    .give_up = give_up,
  };
}
