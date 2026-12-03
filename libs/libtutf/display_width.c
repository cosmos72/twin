/*
 *
 *  Copyright (C) 2002 by Massimiliano Ghilardi
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 */

#include <Tw/datatypes.h>

typedef struct {
  trune rune1, rune2, rune3;
  byte width1, width2, width3;
} width_hashentry;

#include "display_width.h"

static unsigned width_from_hashtable(trune r) {
  const unsigned key = r % width_prime;
  const width_hashentry *entry = &width_table[key];
  if (entry->rune1 == r) {
    return entry->width1;
  }
  if (entry->rune2 == r) {
    return entry->width2;
  }
  if (entry->rune3 == r) {
    return entry->width3;
  }
  return 1;
}

/*
 * these codepoints are always wide, do not analyze them
 * TODO: improve 3-make-display-width.bash and autogenerate always_wide()
 */
static unsigned always_wide(trune r) {
  return (r >= 0x2F00 && r <= 0x2FD5) ||   /**/
         (r >= 0x3250 && r <= 0xA48C) ||   /**/
         (r >= 0xAC00 && r <= 0xD7A3) ||   /**/
         (r >= 0xF900 && r <= 0xFAFF) ||   /**/
         (r >= 0x17000 && r <= 0x18CDA) || /**/
         (r >= 0x18E00 && r <= 0x19191) || /**/
         (r >= 0x1B000 && r <= 0x1B128) || /**/
         (r >= 0x1B170 && r <= 0x1B2FB) || /**/
         (r >= 0x1F442 && r <= 0x1F4FC) || /**/
         (r >= 0x1F947 && r <= 0x1F9FF) || /**/
         (r >= 0x20000 && r <= 0x3FFFF);
}

unsigned Tutf_codepoint_display_width(trune r) {
  if (r <= 126) {
    return (unsigned)(r >= 32);
#if 0
  } else if (r < 0x0600) {
    return (unsigned)(r >= 0x9F && r != 0xAD);
#endif /* 0 */
  } else if (r >= 0x180000) {
    return 2; /* easy, rune is already tagged as wide */
  } else if (r >= 0x2F00 && r <= 0x3FFFF && always_wide(r)) {
    return 2;
  }
  return width_from_hashtable(r);
}