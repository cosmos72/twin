/*
 *  xft_render.cpp  --  draw tcells on X11 window using multiple XftFonts
 *
 *  Copyright (C) 1999-2026 by Massimiliano Ghilardi
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 */

#include "hw_x/xft_driver.h"
#include "hw_x/xft_render.h"

xft_render::xft_render(xft_driver &driver) //
    : driver_(driver), x0_(0), y0_(0), x_(0), chars_n_(0) {
}

void xft_render::DrawCells(dat x, dat y, const tcell *cells, ldat len) {
  if (len <= 0) {
    return;
  }

  x_ = x0_ = (x - driver_.xhw_startx) * driver_.xwfont;
  y0_ = (y - driver_.xhw_starty) * driver_.xhfont;

  /*
   * XftDraw* functions do not erase the existing character before drawing a new one,
   * and when they draw a character, they only draw the strokes, so you see some of the
   * previous character "underneath" the new one. Solution: first draw a rectangle using
   * background color, then draw the text on top of it using foreground color.
   */
  XftDrawRect(driver_.xtdraw, driver_.xtbg, x0_, y0_, len * driver_.xwfont, driver_.xhfont);

  // some font glyphs, including '_' in Dejavu Sans Mono,
  // slightly bleed outside expected bounding box => clip them
  const XRectangle whole_rectangle = {0, 0, (unsigned short)(len * driver_.xwfont),
                                      (unsigned short)driver_.xhfont};
  XftDrawSetClipRectangles(driver_.xtdraw, x0_, y0_, &whole_rectangle, 1);

  chars_n_ = 0;

  byte step = 1;
  for (ldat i = 0; i < len; i += step) {
    const trune r = TRUNE(cells[i]);
    const trune next_r = i + 1 < len ? TRUNE(cells[i + 1]) : TRUNE0;
    step = DrawRune(r, next_r, whole_rectangle);
  }

  Flush();
  XftDrawSetClip(driver_.xtdraw, None);
}

byte xft_render::DrawRune(trune r, trune next_r, const XRectangle &whole_rectangle) {

  // flush buffer if full, before appending more runes */
  if (chars_n_ >= TW_SMALLBUFF) {
    Flush();
  }

  enum CLIP_LR { CLIP_NONE, CLIP_LEFT, CLIP_RIGHT } clip_lr = CLIP_NONE;
  byte rune_width = 1;

  if (trune_is_wide(r)) {
    const trune r32 = trune_wide_to_utf32(r);
    const bool wide_left = trune_is_wide_left(r);
    if (wide_left && trune_is_wide_right(next_r) && //
        r32 == trune_wide_to_utf32(next_r)) {
      // good, we are drawing both halves of a wide rune: skip the right half in cells[i+1]
      rune_width = 2;
    } else {
      // use clipping to draw only half of a wide rune
      clip_lr = wide_left ? CLIP_LEFT : CLIP_RIGHT;
    }
    r = r32;
  }

  if (r == ' ') {
    // no need to actually draw spaces, just skip the correct amount of pixels
    return Advance(rune_width);
  }

  // choose the font for drawing rune r
  XftFont *font = NULL;
  if ((r < ' ' || r > '~') && !(font = driver_.FindOrLoadFontForRune(r, rune_width))) {
    // no available font contains rune, so draw either:
    // 1. space if attempting to draw the right half of a wide rune
    // 2. replacement character in other cases
    if (clip_lr == CLIP_RIGHT) {
      // no need to actually draw spaces, just skip the correct amount of pixels
      return Advance(rune_width);
    }
    r = 0xFFFD;
    clip_lr = CLIP_NONE;
  }

  XftFont *font0 = driver_.xtfonts[0];
  if (!font) {
    font = font0;
  }
  if (clip_lr == CLIP_NONE) {
    const XftCharFontSpec c = {font, (FcChar32)r, (short)x_,
                               (short)(y0_ + font->ascent + (driver_.xhfont - font->height) / 2)};
    // position of trune r and subsequent ones is correct even if trune r is wide
    // and font is narrow, which may happen if an appropriate font was not found
    chars_[chars_n_++] = c;
    return Advance(rune_width);
  }

  // use clipping to draw only half of a wide rune
  //
  // Note: draw out-of-order, i.e. execute the snippet below without flushing chars_.
  // It works because x_ is then updated for any following character(s)

  const XRectangle clip_rectangle = {0, 0, (unsigned short)driver_.xwfont,
                                     (unsigned short)driver_.xhfont};
  XftDrawSetClipRectangles(driver_.xtdraw, x_, y0_, &clip_rectangle, 1);
  const FcChar32 ch = r;
  XftDrawString32(driver_.xtdraw, driver_.xtfg, font,
                  x_ - (clip_lr == CLIP_RIGHT ? driver_.xwfont : 0), //
                  y0_ + font->ascent + (driver_.xhfont - font->height) / 2, &ch, 1);
  XftDrawSetClipRectangles(driver_.xtdraw, x0_, y0_, &whole_rectangle, 1);
  return Advance(rune_width);
}

int xft_render::Advance(byte rune_width) {
  x_ += driver_.xwfont * rune_width;
  return rune_width;
}

void xft_render::Flush() {
  if (chars_n_) {
    XftDrawCharFontSpec(driver_.xtdraw, driver_.xtfg, chars_, chars_n_);
    chars_n_ = 0;
  }
}
