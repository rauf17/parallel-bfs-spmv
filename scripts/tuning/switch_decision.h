// switch_decision.h
//
// A stub for the direction switch decision, used only to prepare the tuning of
// alpha and beta. It is a pure function of five counts and the current
// direction. It does not run any search and it does not touch a graph.
//
// Rules (Beamer et al., 2012):
//   push to pull when m_f > m_u / alpha
//   pull to push when n_f < n / beta
// Equality does not switch: with m_f exactly equal to m_u / alpha the search
// stays in push, and with n_f exactly equal to n / beta it stays in pull.
// The tests are done in whole numbers (m_f * alpha > m_u, n_f * beta < n), so
// there is no rounding.
//
// m_f is the number of edges out of the frontier, m_u the number of edges out
// of vertices not yet visited, n_f the number of frontier vertices and n the
// number of vertices.

#ifndef SWITCH_DECISION_H
#define SWITCH_DECISION_H

#include <cstdint>

enum Direction { DIR_PUSH, DIR_PULL };

// Returns the direction to use for the next level. alpha and beta are at least 1.
inline Direction next_direction(uint64_t m_f, uint64_t m_u, uint64_t n_f,
                                uint64_t n, uint64_t alpha, uint64_t beta,
                                Direction current) {
  if (current == DIR_PUSH) {
    return (m_f * alpha > m_u) ? DIR_PULL : DIR_PUSH;
  }
  return (n_f * beta < n) ? DIR_PUSH : DIR_PULL;
}

#endif  // SWITCH_DECISION_H
