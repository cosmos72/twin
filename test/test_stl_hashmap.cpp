/* Copyright (C) 2000-2020 by Massimiliano Ghilardi
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 */

#include <Tw/inttypes.h> // trune, byte

#include <tstl/any.h>
#include <tstl/string.h>
#include <tstl/hashmap.h>

#include <limits>

#undef TUTF_DISPLAY_WIDTH_H
#include "../libs/libtutf/display_width.h"

#include "compiler.h" // N_OF()

template <class KEY, class VALUE> static void test_stl_hashmap_KV() {
  Hashmap<KEY, VALUE> m;
  const KEY maxkey = std::numeric_limits<KEY>::max();
  size_t n = maxkey < 1000 ? maxkey : 1000;
  for (size_t i = 0; i < n; ++i) {
    assert(m.size() == i);
    KEY k(i);
    VALUE v(i);
    std::pair<VALUE *, bool> res = m.try_emplace(k, v);
    assert(res.first != NULL);
    assert(res.second);
    assert(m.find(k) != NULL);
    assert(m.size() == i + 1);
    assert(!m.empty());
  }
  assert(m.size() == n);
  for (size_t i = 0; i < n; ++i) {
    KEY k(i);
    VALUE v(i);
    VALUE *addr = m.find(k);
    assert(addr != NULL);
    assert(*addr == v);
    assert(m.size() == n - i);
    assert(!m.empty());
    assert(m.erase(k));
  }
  assert(m.size() == 0);
  assert(m.empty());
}

static void maybe_insert_display_width(Hashmap<trune, byte> &m, trune r, byte width) {
  if (r) {
    assert(m.try_emplace(r, width).second);
  }
}

static void test_stl_hashmap_display_width() {
  Hashmap<trune, byte> m;
  for (size_t i = 0; i < N_OF(width_table); ++i) {
    const width_hashentry &entry = width_table[i];
    maybe_insert_display_width(m, entry.rune1, entry.width1);
    maybe_insert_display_width(m, entry.rune2, entry.width2);
    maybe_insert_display_width(m, entry.rune3, entry.width3);
  }
}

void test_stl_hashmap() {
  test_stl_hashmap_KV<char, int>();
  test_stl_hashmap_KV<signed char, int>();
  test_stl_hashmap_KV<unsigned char, int>();
  test_stl_hashmap_KV<short, int>();
  test_stl_hashmap_KV<int, int>();
  test_stl_hashmap_KV<long, int>();
  test_stl_hashmap_display_width();
}
