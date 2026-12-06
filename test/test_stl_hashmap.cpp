/* Copyright (C) 2000-2020 by Massimiliano Ghilardi
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 */
#include "stl/any.h"
#include "stl/string.h"
#include "stl/hashmap.h"

#include <limits>

template <class KEY, class VALUE> static void test_stl_hashmap_KV() {
  Hashmap<KEY, VALUE> m;
  const KEY maxkey = std::numeric_limits<KEY>::max();
  size_t n = maxkey < 1000 ? maxkey : 1000;
  for (size_t i = 0; i < n; ++i) {
    assert(m.size() == i);
    KEY k(i);
    VALUE v(i);
    assert(m.try_emplace(k, v) != NULL);
    assert(m.find(k) != NULL);
    assert(m.size() == i + 1);
    assert(!m.empty());
  }
  assert(m.size() == n);
  for (size_t i = 0; i < n; ++i) {
    KEY k(i);
    assert(m.find(k) != NULL);
    assert(m.size() == n - i);
    assert(!m.empty());
    assert(m.erase(k));
  }
  assert(m.size() == 0);
  assert(m.empty());
}

void test_stl_hashmap() {
  test_stl_hashmap_KV<char, int>();
  test_stl_hashmap_KV<signed char, int>();
  test_stl_hashmap_KV<unsigned char, int>();
  test_stl_hashmap_KV<short, int>();
  test_stl_hashmap_KV<int, int>();
  test_stl_hashmap_KV<long, int>();
}
