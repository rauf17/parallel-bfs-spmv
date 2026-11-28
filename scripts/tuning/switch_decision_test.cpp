// switch_decision_test.cpp
//
// Checks next_direction on hand worked values, in both directions, including
// the equality cases. Prints one line per case and exits 1 if any case fails.

#include <cstdio>

#include "switch_decision.h"

static int failures = 0;

// Runs one case and prints PASS or FAIL.
static void check(const char* name, uint64_t m_f, uint64_t m_u, uint64_t n_f,
                  uint64_t n, uint64_t alpha, uint64_t beta, Direction cur,
                  Direction want) {
  Direction got = next_direction(m_f, m_u, n_f, n, alpha, beta, cur);
  bool ok = (got == want);
  if (!ok) failures++;
  std::printf("%s %s (got %s)\n", ok ? "PASS" : "FAIL", name,
              got == DIR_PUSH ? "push" : "pull");
}

int main() {
  check("push, m_f 10, m_u 100, alpha 14: 10 > 7.14 so pull", 10, 100, 1, 1000, 14, 24, DIR_PUSH, DIR_PULL);
  check("push, m_f 7, m_u 100, alpha 14: 7 < 7.14 so stay push", 7, 100, 1, 1000, 14, 24, DIR_PUSH, DIR_PUSH);
  check("push, m_f 10, m_u 100, alpha 10: equality, stay push", 10, 100, 1, 1000, 10, 24, DIR_PUSH, DIR_PUSH);
  check("push, m_f 11, m_u 100, alpha 10: just above, pull", 11, 100, 1, 1000, 10, 24, DIR_PUSH, DIR_PULL);
  check("pull, n_f 10, n 240, beta 24: 10 < 10 false, equality, stay pull", 0, 0, 10, 240, 14, 24, DIR_PULL, DIR_PULL);
  check("pull, n_f 9, n 240, beta 24: 9 < 10, go push", 0, 0, 9, 240, 14, 24, DIR_PULL, DIR_PUSH);
  check("pull, n_f 500, n 1000, beta 18: large frontier, stay pull", 0, 0, 500, 1000, 15, 18, DIR_PULL, DIR_PULL);
  check("push, m_u 0, m_f 1: any edge beats 0, pull", 1, 0, 1, 1000, 14, 24, DIR_PUSH, DIR_PULL);
  check("push, m_f 0, m_u 0: 0 > 0 false, stay push", 0, 0, 1, 1000, 14, 24, DIR_PUSH, DIR_PUSH);
  check("pull ignores m_f: m_f huge, n_f 1, n 1000, beta 24, go push", 99999, 1, 1, 1000, 14, 24, DIR_PULL, DIR_PUSH);
  std::printf("%s\n", failures == 0 ? "all cases passed" : "SOME CASES FAILED");
  return failures == 0 ? 0 : 1;
}
