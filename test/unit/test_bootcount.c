/* No test framework here: cc -std=c11 -I src test/unit/test_bootcount.c src/bootcount.c && ./a.out */
#include <stdio.h>
#include <stdlib.h>

#include "bootcount.h"

static int failures;

#define CHECK(cond)                                                   \
  do {                                                                \
    if (!(cond)) {                                                    \
      printf("%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); \
      failures++;                                                     \
    }                                                                 \
  } while (0)

static int starts_until_giving_up(uint32_t kept) {
  for (int start = 1; start <= 2 * BOOTCOUNT_LIMIT; start++) {
    struct bootcount b = bootcount_next(kept);
    if (b.give_up) {
      return start;
    }
    kept = b.kept;
  }
  return 0;
}

static void the_limits_start_gives_up(void) {
  CHECK(starts_until_giving_up(BOOTCOUNT_CLEARED) == BOOTCOUNT_LIMIT);
}

static void a_word_counted_by_nothing_else_is_a_first_start(void) {
  const uint32_t words[] = {0x00000000u, 0xffffffffu, 0xdeadbeefu, bootcount_next(bootcount_next(0).kept).kept & 0xffu};
  for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++) {
    CHECK(!bootcount_next(words[i]).give_up);
    CHECK(starts_until_giving_up(words[i]) == BOOTCOUNT_LIMIT);
  }
}

static void giving_up_clears_the_count(void) {
  uint32_t         kept = BOOTCOUNT_CLEARED;
  struct bootcount b;
  do {
    b    = bootcount_next(kept);
    kept = b.kept;
  } while (!b.give_up);
  CHECK(b.kept == BOOTCOUNT_CLEARED);
}

int main(void) {
  the_limits_start_gives_up();
  a_word_counted_by_nothing_else_is_a_first_start();
  giving_up_clears_the_count();
  if (failures) {
    printf("%d failed\n", failures);
  }
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
