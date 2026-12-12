/*
 *  xft_render.h  --  draw tcells on X11 window using multiple XftFonts
 *
 *  Copyright (C) 1999-2026 by Massimiliano Ghilardi
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 */

#include <Tw/inttypes.h>
#include <Tw/tcell.h>
#include <Tw/Tw_defs.h> // TW_SMALLBUFF

#include <X11/Xft/Xft.h> // XftCharFontSpec, XftFont
#include <X11/Xlib.h>    // XRectangle

class xft_driver;

class xft_render {
public:
  xft_render(xft_driver &driver);

  void DrawCells(dat x, dat y, const tcell *cells, ldat len);

private:
  /// @return number of consumed runes.
  /// requires pre-setup and post-cleanup done by DrawCells()
  byte DrawRune(trune r, trune next_r, const XRectangle &whole_rectangle);

  int Advance(byte rune_width);

  void Flush();

private:
  xft_driver &driver_;
  // absolute pixel position where to draw chars_[]
  int x0_;
  int y0_;
  // absolute pixel position where to draw next rune
  int x_;

  // number of elements in chars_
  ldat chars_n_;

  // enough space for TW_SMALLBUFF runes,
  // plus by two extra slots for drawing replacement characters for wide runes
  XftCharFontSpec chars_[TW_SMALLBUFF + 2];
};
