
#ifndef TWIN_STL_POWER2_H
#define TWIN_STL_POWER2_H

#include "stl/macros.h" // NOTHROW

#include <cstddef> // size_t

inline size_t is_power2(size_t n) NOTHROW {
  return n != 0 && (n & (n - 1)) == 0;
}

/// @return n rounded down to the nearest power of two.
/// if n == 0, return 1
inline size_t floor_power2(size_t n) NOTHROW {
  if (n == 0) {
    return 1;
  }
#if defined(__GNUC__)
  const size_t max_n = ~(size_t)0;
  const size_t max_power2 = ~(max_n >> 1);
  const unsigned zeroes = __builtin_clzl(n);
  return max_power2 >> zeroes;
#else
  n |= n >> 1;
  n |= n >> 2;
  n |= n >> 4;
  n |= n >> 8;
  n |= n >> 16;
  if (sizeof(n) > 4) {
    n |= n >> 32;
  }
  return n & ~(n >> 1);
#endif
}

/// @return n rounded up to the nearest power of two.
/// if no such power of two exists, return the largest power of two that fits size_t
inline size_t ceil_power2(size_t n) NOTHROW {
  const size_t max_n = ~(size_t)0;
  const size_t max_power2 = ~(max_n >> 1);
  if (n - 1 >= max_power2 - 1) {
    // also catches n == 0
    return n ? max_power2 : 1;
  }
  return floor_power2((n << 1) - 1);
}

#endif /* TWIN_STL_POWER2_H */
