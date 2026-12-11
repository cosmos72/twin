/*
 *  hw_xft.c  --  functions to let twin display on X11 with truetype fonts.
 *
 *  Copyright (C) 1999-2001 by Massimiliano Ghilardi
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 */

#include <Tw/Twkeys.h>
#include <Tutf/Tutf.h>
#include <Tutf/Tutf_defs.h>

#include "twin.h"
#include "alloc.h"
#include "main.h"
#include "data.h"
#include "remote.h"

#include "common.h"
#include "hw.h"
#include "hw_private.h"
#include "hw_dirty.h"
#include "log.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <X11/Xmd.h> /* CARD32 */
#include <X11/Xft/Xft.h>
#include <fontconfig/fontconfig.h>

#define THIS "hw_xft"

#include "hw_x/flavor.h"
#undef HW_X_DRIVER
#define HW_X_DRIVER HW_XFT

#include "hw_x/features.h"
#include "hw_x/driver.h"
#include "hw_x/keyboard.h"

TW_ATTR_HIDDEN void xft_driver::DrawCell(dat x, dat y, tcolor col, tcell cell) {
  DrawCells(x, y, col, &cell, 1);
}

// draw the runes from cells[0...len-1] using specified tcolor
TW_ATTR_HIDDEN void xft_driver::DrawCells(dat x, dat y, tcolor col, const tcell *cells, udat len) {
  SetColors(col);
  /*
   * XftDrawStringUtf8 doesn't erase the existing character before it draws a new one,
   * and when it draws the new character, it only draws the strokes, so you see some of the
   * previous character "underneath" the new one. Solution: first draw a rectangle using
   * background color, then draw the text on top of it using foreground color.
   */
  int startx = (x - this->xhw_startx) * this->xwfont;
  const int starty = (y - this->xhw_starty) * this->xhfont;
  XftFont *font0 = this->xtfonts[0];
  XftFont *font = font0;

  XftDrawRect(this->xtdraw, this->xtbg, startx, starty, len * this->xwfont, this->xhfont);

  unsigned rune_n = 0;
  // enough space for TW_SMALLBUFF runes,
  // plus by two extra slots for drawing replacement characters for wide runes
  FcChar32 buf[TW_SMALLBUFF + 2];

  for (int i = 0; i < len; ++i) {
    trune r = TRUNE(cells[i]);
    enum CLIP_LR { CLIP_NONE, CLIP_LEFT, CLIP_RIGHT } clip_lr = CLIP_NONE;
    bool wide = false;

    if (trune_is_wide(r)) {
      trune s, r32 = trune_wide_to_utf32(r);
      const bool wide_left = trune_is_wide_left(r);
      if (wide_left && i + 1 < len &&                     //
          trune_is_wide_right(s = TRUNE(cells[i + 1])) && //
          r32 == trune_wide_to_utf32(s)) {
        // good, we are drawing both halves of a wide rune: skip the right half
        wide = true;
        i++;
      } else {
        // use clipping to draw only half of a wide rune
        clip_lr = wide_left ? CLIP_LEFT : CLIP_RIGHT;
      }
      r = r32;
    }
    // choose the font for drawing rune r
    XftFont *rfont = NULL;
    if ((r < ' ' || r > '~') && !(rfont = FontForRune(r))) {
      // no available font contains rune, so draw replacement character instead
      r = 0xFFFD;
      clip_lr = CLIP_NONE;
    }
    if (!rfont) {
      rfont = font0;
    }
    // flush buffer if full, before appending more runes */
    if (rune_n >= TW_SMALLBUFF || font != rfont || clip_lr != CLIP_NONE) {
      XftDrawString32(this->xtdraw, this->xtfg, font, startx, starty + font->ascent, buf, rune_n);
      startx += rune_n * this->xwfont;
      font = rfont;
      rune_n = 0;
    }

    if (clip_lr == CLIP_NONE) {
      buf[rune_n++] = r;
      // some fonts claim to contain wide glyphs while the font itself is NOT wide,
      // or we may be drawing a replacement character:
      // in both cases, draw a space after the rune
      if (wide && rfont->max_advance_width < 2 * this->xwfont) {
        buf[rune_n++] = ' ';
      }
      continue;
    }

    // use clipping to draw only half of a wide rune
    //
    // Note: we could draw out-of-order, i.e. execute the snippet below without flushing buf,
    // as long as we append a single space to buf IF there are more characters to draw
    // and IF font == font0

    const int drawx = startx + rune_n * this->xwfont;
    const XRectangle rectangle = {0, 0, (unsigned short)this->xwfont, (unsigned short)this->xhfont};
    XftDrawSetClipRectangles(this->xtdraw, drawx, starty, &rectangle, 1);
    const FcChar32 ch = r;
    XftDrawString32(this->xtdraw, this->xtfg, font,
                    drawx - (clip_lr == CLIP_RIGHT ? this->xwfont : 0), //
                    starty + font->ascent, &ch, 1);
    XftDrawSetClip(this->xtdraw, None);
  }

  if (rune_n) {
    XftDrawString32(this->xtdraw, this->xtfg, font, startx, starty + font->ascent, buf, rune_n);
  }
}

#include "hw_x/util.h"
#include "hw_x/common.h"

TW_ATTR_HIDDEN void xft_driver::CopyColor(trgb rgb, unsigned long pixel, XftColor *dst) {
  dst->pixel = pixel;
  dst->color.red = 257 * (udat)TRED(rgb);
  dst->color.green = 257 * (udat)TGREEN(rgb);
  dst->color.blue = 257 * (udat)TBLUE(rgb);
  dst->color.alpha = 0xFFFF;
}

/* manage foreground/background colors */

TW_ATTR_HIDDEN void xft_driver::SetFg(const trgb fg) {
  if (this->xrgb_fg != fg) {
    this->xrgb_fg = fg;
    if (this->xtruecolor) {
      const unsigned long pixel = ColorToPixel(fg);
      XSetForeground(this->xdisplay, this->xgc, this->xsgc.foreground = pixel);
      CopyColor(fg, pixel, this->xtfg);
    } else {
      const byte index = TrueColorToPalette256(fg);
      XSetForeground(this->xdisplay, this->xgc, this->xsgc.foreground = this->xpalette[index]);
      this->xtfg = this->xtpalette[index];
    }
  }
}

TW_ATTR_HIDDEN void xft_driver::SetBg(const trgb bg) {
  if (this->xrgb_bg != bg) {
    this->xrgb_bg = bg;
    if (this->xtruecolor) {
      const unsigned long pixel = ColorToPixel(bg);
      XSetBackground(this->xdisplay, this->xgc, this->xsgc.background = pixel);
      CopyColor(bg, pixel, this->xtbg);
    } else {
      const byte index = TrueColorToPalette256(bg);
      XSetBackground(this->xdisplay, this->xgc, this->xsgc.background = this->xpalette[index]);
      this->xtbg = this->xtpalette[index];
    }
  }
}

TW_ATTR_HIDDEN void xft_driver::SetColors(const tcolor col) {
  SetFg(TCOLFG(col));
  SetBg(TCOLBG(col));
}

TW_ATTR_HIDDEN ldat xft_driver::CalcFontScore(udat fontwidth, udat fontheight, int weight,
                                              XftFont *font, Chars family) {
  if (FC_CHARSET_MAP_SIZE >= 256 / 32) {
    FcChar32 map[FC_CHARSET_MAP_SIZE] = {}, *ptr = map, mask = (FcChar32)-1;
    FcChar32 next, first = FcCharSetFirstPage(font->charset, map, &next);
    /* check that font contains at least ASCII (space is not necessary since it's blank) */
    if (first == FC_CHARSET_DONE || first > ' ' + 1) {
      return 0;
    }
    if (first == 0) {
      first = 32;
    } else {
      if (first < ' ') {
        FcChar32 n = ' ' - first;
        first = 32;
        map[0] >>= n;
        mask >>= n;
      }
      if ((map[0] & mask) != mask) {
        return 0;
      }
    }
    ptr++;
    while (first < '~') {
      if (ptr >= map + FC_CHARSET_MAP_SIZE) {
        return 0;
      }
      mask = (FcChar32)-1;
      if ('~' - first < 32)
        mask >>= '~' - first;
      if ((ptr[0] & mask) != mask) {
        return 0;
      }
      first += 32;
      ptr++;
    }
  }
  ldat score = FontScoreOf(fontwidth, fontheight, (ldat)font->max_advance_width,
                           (ldat)font->ascent + font->descent);
  /* slightly prefer regular weight fonts */
  if (weight < FC_WEIGHT_REGULAR) {
    score -= (FC_WEIGHT_REGULAR - weight + 8) / 16;
  } else if (weight > FC_WEIGHT_REGULAR) {
    score -= (weight - FC_WEIGHT_REGULAR + 8) / 16;
  }
  /* slightly prefer fonts with "DejaVu" "Sans" or "Mono" in their name */
  if (!family.contains(Chars("DejaVu")) && !family.contains(Chars("dejavu"))) {
    score -= 2;
  }
  if (!family.contains(Chars("Sans")) && !family.contains(Chars("sans")) &&
      !family.contains(Chars("Mono")) && !family.contains(Chars("mono"))) {
    score--;
  }
  return score;
}

static FcPattern *xft_CreateFcPattern(int fontheight) {
  FcPattern *pattern = FcPatternCreate();
  if (!pattern) {
    return NULL;
  }
  FcCharSet *charset = FcCharSetCreate();
  if (charset) {
    FcCharSetAddChar(charset, ' ');
    FcCharSetAddChar(charset, 'A');
    FcCharSetAddChar(charset, 'z');
    FcCharSetAddChar(charset, '~');
    FcPatternAddCharSet(pattern, FC_CHARSET, charset);
  }
  FcPatternAddBool(pattern, FC_OUTLINE, FcTrue);
  FcPatternAddBool(pattern, FC_SCALABLE, FcTrue);
  FcPatternAddInteger(pattern, FC_SPACING, FC_MONO);
  FcPatternAddDouble(pattern, FC_PIXEL_SIZE, fontheight * 5 / 6);
  FcPatternAddInteger(pattern, FC_SLANT, FC_SLANT_ROMAN);
  // FcPatternAddInteger(pattern, FC_WEIGHT, FC_WEIGHT_REGULAR);

  FcConfigSubstitute(NULL, pattern, FcMatchPattern);
  FcDefaultSubstitute(pattern);

  return pattern;
}

static FcFontSet *xft_CreateFcFontSet(FcPattern *pattern) {
  FcResult result;
  FcFontSet *fonts = FcFontSort(NULL, pattern, FcTrue, NULL, &result);

  if (fonts && result != FcResultMatch) {
    FcFontSetDestroy(fonts);
    fonts = NULL;
  }
  return fonts;
}

/* return selected font */
TW_ATTR_HIDDEN XftFont *xft_driver::AutodetectFont(const char *family_or_path, udat fontwidth,
                                                   udat fontheight) {
  XftFont *best_font = NULL;
  ldat best_score = TW_MINLDAT;
  const Chars search_arg = Chars::from_c(family_or_path);
  Chars search_family;
  Chars search_path;
  if (search_arg.contains('.') || search_arg.contains('/')) {
    search_path = search_arg;
  } else {
    search_family = search_arg;
  }

  /*
   * find a usable font as follows
   *    an xft font (outline=true, scalable=true)
   *    monospace (spacing=100)
   *    not italic (slant=0)
   *    medium weight (50 <= weight <= 200)
   *    highest font score (closest to fontwidth X fontheight)
   */
  FcPattern *pattern = xft_CreateFcPattern(fontheight);
  if (!pattern) {
    return NULL;
  }
  FcFontSet *fontset = xft_CreateFcFontSet(pattern);
  if (!fontset) {
    FcPatternDestroy(pattern);
    return NULL;
  }

  log(INFO) << "      found " << fontset->nfont << " monospace fonts: ";
  for (int i = 0; i < fontset->nfont; ++i) {
    XftFont *font;
    FcPattern *pattern_i = fontset->fonts[i];
    FcChar8 *fc_family_i, *fc_file_i;
    if (FcPatternGetString(pattern_i, FC_FAMILY, 0, &fc_family_i) != FcResultMatch) {
      fc_family_i = NULL;
    }
    if (FcPatternGetString(pattern_i, FC_FILE, 0, &fc_file_i) != FcResultMatch) {
      fc_file_i = NULL;
    }
    Chars file_i = Chars::from_c((const char *)fc_file_i);
    Chars family_i = Chars::from_c((const char *)fc_family_i);
    int weight;
    if (FcPatternGetInteger(pattern_i, FC_WEIGHT, 0, &weight) != FcResultMatch ||
        weight < FC_WEIGHT_LIGHT || weight > FC_WEIGHT_BOLD) {
      continue;
    }
    log(INFO) << Chars(", ", i == 0 ? 0 : 2) << family_i;

    if (bool(search_path)     ? file_i.contains(search_path)
        : bool(search_family) ? family_i.contains(search_family)
                              : true) {
      /* ok, font matches requested text */
    } else {
      log(INFO) << " [x]";
      continue;
    }

    FcPattern *prepared = FcFontRenderPrepare(NULL, pattern, pattern_i);
    if (!prepared) {
      log(INFO) << " [-]";
    } else if (!(font = XftFontOpenPattern(this->xdisplay, prepared))) {
      log(INFO) << " [-]";
      FcPatternDestroy(pattern_i);
    } else {
      /* XftFontOpenPattern() takes ownership of the FcPattern argument: */
      /* cannot touch duplicated pattern_i anymore */
      ldat score = CalcFontScore(fontwidth, fontheight, weight, font, family_i);
      log(INFO) << " [" << score << "]";
      if (!best_font || score > best_score) {
        if (best_font) {
          XftFontClose(this->xdisplay, best_font);
        }
        best_font = font;
        best_score = score;
      }
    }
  }
  FcFontSetDestroy(fontset);
  log(INFO) << "\n";
  return best_font;
}

TW_ATTR_HIDDEN bool xft_driver::LoadFont(const char *family_or_path, udat fontwidth,
                                         udat fontheight) {
  XftFont *font = AutodetectFont(family_or_path, fontwidth, fontheight);
  if (!font) {
    font = XftFontOpenName(this->xdisplay, DefaultScreen(this->xdisplay), "Mono");
  }

  if (font) {
    this->xtfont_n = 1;
    this->xtfonts[0] = font;
    this->xwidth = (this->xwfont = font->max_advance_width) * (hw->X = GetDisplayWidth());
    this->xhfont = (this->xupfont = font->ascent) + font->descent;
    this->xheight = this->xhfont * (hw->Y = GetDisplayHeight());

    FcPattern *pattern = font->pattern;
    FcChar8 *fc_fullname;
    Chars fullname;
    if (FcPatternGetString(pattern, FC_FULLNAME, 0, &fc_fullname) == FcResultMatch) {
      fullname = Chars::from_c((const char *)fc_fullname);
    }
    FcChar8 *fc_file;
    Chars file;
    if (FcPatternGetString(pattern, FC_FILE, 0, &fc_file) == FcResultMatch) {
      file = Chars::from_c((const char *)fc_file);
    }
    double pixelsize;
    if (FcPatternGetDouble(pattern, FC_PIXEL_SIZE, 0, &pixelsize) != FcResultMatch) {
      pixelsize = 0.0 / 0.0;
    }
    log(INFO) << "      selected " << this->xwfont << "x" << this->xhfont //
              << " font `" << fullname << "' pixelsize " << pixelsize     //
              << (bool(file) ? Chars(" file ") : Chars()) << file << "\n";
  }
  return font != NULL;
}

TW_ATTR_HIDDEN bool xft_driver::AllocColor(Visual *visual, Colormap colormap, XColor *color,
                                           unsigned long *pixel, int color_num) {
  XftColor *fcolor;
  XRenderColor rcolor;

  if (!(fcolor = (XftColor *)AllocMem0(sizeof(XftColor)))) {
    log(ERROR) << "      xft_driver.AllocColor(): Out of memory!\n";
    return false;
  }
  rcolor.red = color->red;
  rcolor.green = color->green;
  rcolor.blue = color->blue;
  rcolor.alpha = 0xFFFF;

  if (!XftColorAllocValue(this->xdisplay, visual, colormap, &rcolor, fcolor)) {
    FreeMem(fcolor);
    return false;
  }
  *pixel = fcolor->pixel;
  this->xtpalette[color_num] = fcolor;

  return true;
}

TW_ATTR_HIDDEN Tutf_function xft_driver::UTF_32_to_charset_function(const char *charset) {
  (void)charset;
  /* this is sufficient for XftDrawStringUtf8 */
  return UTF_32_identity;
}

TW_ATTR_HIDDEN void xft_driver::DrawSome(dat x, dat y, ldat len) {
  if (len <= 0) {
    return;
  }
  if (this->xhw_view) {
    if (x >= this->xhw_endx || x + len < this->xhw_startx || y < this->xhw_starty ||
        y >= this->xhw_endy) {
      return;
    }
    if (x + len >= this->xhw_endx)
      len = this->xhw_endx - x;

    if (x < this->xhw_startx) {
      len -= this->xhw_startx - x;
      x = this->xhw_startx;
    }
  }
  const tcell *V = Video + x + y * (ldat)DisplayWidth;
  const tcell *oV = OldVideo + x + y * (ldat)DisplayWidth;
  udat rune_n = 0;

  for (; len; x++, V++, oV++, len--) {
    const tcolor col = TCOLOR(*V);
    if (rune_n && (col != this->xcol || (ValidOldVideo && *V == *oV))) {
      DrawCells(x - rune_n, y, this->xcol, V - rune_n, rune_n);
      rune_n = 0;
    }
    if (!ValidOldVideo || *V != *oV) {
      if (!rune_n) {
        this->xcol = col;
      }
      rune_n++;
    }
  }
  if (rune_n) {
    DrawCells(x - rune_n, y, this->xcol, V - rune_n, rune_n);
  }
}

TW_ATTR_HIDDEN XftFont *xft_driver::FontForRune(trune r) const {
  if (xtfontmap) {
    const byte *res = xtfontmap->find(r);
    if (res) {
      const byte font_index = *res;
      if (font_index < N_OF(xtfonts)) {
        XftFont *font = xtfonts[font_index];
        if (font) {
          return font;
        }
      }
    }
  }
  return xtfonts[0];
}

TW_ATTR_HIDDEN bool xft_driver::InitFontMap() {
  xtfontmap = mem::alloc<TxFontMap>();
  if (xtfontmap) {
    new (xtfontmap) TxFontMap(); // placement new
    return true;
  }
  return false;
}

TW_ATTR_HIDDEN void xft_driver::UpdateFontMap(unsigned font_index) {
  XftFont *font = this->xtfonts[font_index];
  const FcCharSet *charset;
  if (font && (charset = font->charset)) {
    UpdateFontMap(font_index, charset);
  }
}

TW_ATTR_HIDDEN void xft_driver::UpdateFontMap(unsigned font_index, const FcCharSet *charset) {
  FcChar32 map[FC_CHARSET_MAP_SIZE];
  FcChar32 next;
  FcChar32 page = FcCharSetFirstPage(charset, map, &next);
  while (page != FC_CHARSET_DONE) {
    for (unsigned i = 0; i < FC_CHARSET_MAP_SIZE; ++i) {
      FcChar32 bits = map[i];
      for (unsigned j = 0; bits && j < 32; ++j) {
        if (bits & 1) {
          const trune r = page + i * 32 + j;
          xtfontmap->try_emplace(r, font_index);
        }
        bits >>= 1;
      }
    }
    page = FcCharSetNextPage(charset, map, &next);
  }
}

TW_ATTR_HIDDEN void xft_driver::QuitFontMap() {
  if (!xtfontmap) {
    return;
  }
  xtfontmap->~TxFontMap();
  mem::free(xtfontmap);
  xtfontmap = NULL;
}
