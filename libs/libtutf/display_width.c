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

#include "display_width.h"

unsigned Tutf_codepoint_display_width(trune r) {
  if (r <= 126) {
    return r >= 32 ? 1 : 0;
  } else if (r >= 0x180000) {
    return 2; /* easy, rune is already tagged as wide */
  } else if (is_wide_coarse(r)) {
    return 1;
  } else if (is_narrow_coarse(r)) {
    return 0;
  }
  /** TODO: finish implementing */
  return 1;
}