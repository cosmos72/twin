/*
 *  hw_xft.c  --  functions to let twin display on X11 with truetype fonts.
 *
 *  Copyright (C) 1999-2026 by Massimiliano Ghilardi
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 */

#include "hw_x/xft_driver.h" // required by other #include "hw_x/*.h"

#include "hw_x/keyboard.h"
#include "hw_x/util.h"
#include "hw_x/x_common.h"
#include "hw_x/xft_render.h"

#include "hw.h"
#include "hw_private.h"
#include "hw_dirty.h"

#include "twin.h"
#include "alloc.h"
#include "main.h"
#include "data.h"
#include "remote.h"
#include "common.h"
#include "log.h"

#include <Tutf/Tutf_defs.h>

#include <X11/Xlib.h>
#include <X11/keysym.h>
// #include <X11/Xmd.h> /* CARD32 */

#include <cmath> // sqrtf()

TW_ATTR_HIDDEN void xft_driver::CopyColor(trgb rgb, unsigned long pixel, XftColor *dst) {
  dst->pixel = pixel;
  dst->color.red = 257 * (udat)TRED(rgb);
  dst->color.green = 257 * (udat)TGREEN(rgb);
  dst->color.blue = 257 * (udat)TBLUE(rgb);
  dst->color.alpha = 0xFFFF;
}

/* manage foreground/background colors */

TW_ATTR_HIDDEN void xft_driver::SetColors(const tcolor col) {
  SetFg(TCOLFG(col));
  SetBg(TCOLBG(col));
}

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
  ldat score =
      FontScoreOf(fontwidth, fontheight, (ldat)font->max_advance_width, (ldat)font->height);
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

FcPattern *xft_driver::CreateFcPatternForRunes(TRunes runes) const {
  FcPattern *pattern = FcPatternCreate();
  if (!pattern) {
    return NULL;
  }
  if (bool(runes)) {
    FcCharSet *charset = FcCharSetCreate();
    if (charset) {
      for (size_t i = 0; i < runes.size(); ++i) {
        FcCharSetAddChar(charset, (FcChar32)runes[i]);
      }
      FcPatternAddCharSet(pattern, FC_CHARSET, charset);
    }
  }
  FcPatternAddBool(pattern, FC_OUTLINE, FcTrue);
  FcPatternAddBool(pattern, FC_SCALABLE, FcTrue);
  FcPatternAddInteger(pattern, FC_SPACING, FC_MONO);
  FcPatternAddDouble(pattern, FC_PIXEL_SIZE, this->xpixelsize);
  FcPatternAddInteger(pattern, FC_SLANT, FC_SLANT_ROMAN);
  FcPatternAddInteger(pattern, FC_WEIGHT, FC_WEIGHT_REGULAR);

  FcConfigSubstitute(NULL, pattern, FcMatchPattern);
  FcDefaultSubstitute(pattern);

  return pattern;
}

FcFontSet *xft_driver::CreateFcFontSet(FcPattern *pattern) {
  FcResult result;
  FcFontSet *fonts = FcFontSort(NULL, pattern, FcFalse, NULL, &result);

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
  const trune font0_runes[] = {'A', 'z', '~'};

  FcPattern *pattern = CreateFcPatternForRunes(TRunes(font0_runes, N_OF(font0_runes)));
  if (!pattern) {
    return NULL;
  }
  FcFontSet *fontset = CreateFcFontSet(pattern);
  // CreateFcFontSet() takes ownership of pattern only if successful
  if (!fontset) {
    FcPatternDestroy(pattern);
    return NULL;
  }

  log(INFO) << "      found " << fontset->nfont << " monospace fonts";
  Chars sep(": ");
  for (int i = 0; i < fontset->nfont; ++i) {
    FcPattern *fontset_i = fontset->fonts[i];
    FcChar8 *fc_family_i;
    if (FcPatternGetString(fontset_i, FC_FAMILY, 0, &fc_family_i) != FcResultMatch) {
      fc_family_i = NULL;
    }
    Chars family_i = Chars::from_c((const char *)fc_family_i);

    // try to preload font "Noto Color Emoji" because listing which runes are emojis
    // is laborious
    if (family_i == Chars("Noto Color Emoji")) {
      this->xtfonts[1] = TryLoadFont(pattern, fontset_i);
      log(INFO) << sep << family_i << " [+]";
      sep = Chars(", ");
      continue;
    }
    FcChar8 *fc_file_i;
    if (FcPatternGetString(fontset_i, FC_FILE, 0, &fc_file_i) != FcResultMatch) {
      fc_file_i = NULL;
    }
    Chars file_i = Chars::from_c((const char *)fc_file_i);
    if (bool(search_path)     ? file_i.contains(search_path)
        : bool(search_family) ? family_i.contains(search_family)
                              : true) {
      // ok, font matches requested text
    } else {
      continue;
    }
    int weight;
    if (FcPatternGetInteger(fontset_i, FC_WEIGHT, 0, &weight) != FcResultMatch ||
        weight < FC_WEIGHT_LIGHT || weight > FC_WEIGHT_BOLD) {
      continue;
    }
    XftFont *font = TryLoadFont(pattern, fontset_i);
    if (font) {
      ldat score = CalcFontScore(fontwidth, fontheight, weight, font, family_i);
      if (score > 0) {
        log(INFO) << sep << family_i << " [" << score << "]";
        sep = Chars(", ");
      }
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

TW_ATTR_HIDDEN XftFont *xft_driver::TryLoadFont(FcPattern *pattern, FcPattern *fontset_i) {
  // TODO: add width argument and if does not match max_advance_width of opened font,
  // then close and reopen it slightly rescaled with
  // an FcMatrix(width/max_advance_width, 0, 0, width/max_advance_width)
  // i.e. keeping the aspect ratio
  FcPattern *prepared = FcFontRenderPrepare(NULL, pattern, fontset_i);
  if (!prepared) {
    return NULL;
  }
  // if successful, XftFontOpenPattern() takes ownership of the FcPattern argument:
  // cannot touch prepared anymore
  XftFont *font = XftFontOpenPattern(this->xdisplay, prepared);
  if (!font) {
    FcPatternDestroy(prepared);
  }
  return font;
}

TW_ATTR_HIDDEN bool xft_driver::LoadInitialFonts(const char *family_or_path, udat fontwidth,
                                                 udat fontheight) {
  // fractional part is intentionally zero
  this->xpixelsize = fontheight * 5 / 6;

  XftFont *font = AutodetectFont(family_or_path, fontwidth, fontheight);
  if (!font) {
    font = XftFontOpenName(this->xdisplay, DefaultScreen(this->xdisplay), "Mono");
    if (!font) {
      return false;
    }
  }
  this->xtfonts[0] = font;
  this->xtfont_n = this->xtfonts[1] ? 2 : 1; /* can contain preloaded font "Noto Color Emoji" */
  this->xwfont = font->max_advance_width;
  this->xhfont = font->height;
  this->xupfont = font->ascent;
  this->xwidth = font->max_advance_width * (hw->X = GetDisplayWidth());
  this->xheight = font->height * (hw->Y = GetDisplayHeight());

  for (unsigned i = 0; i < this->xtfont_n; ++i) {
    const byte font_width = i ? 2 : 1; // xtfonts[0] is narrow, xtfonts[1] is wide emojis
    UpdateFontMap(i, font_width);
    LogFont(this->xtfonts[i]);
  }
  return true;
}

TW_ATTR_HIDDEN XftFont *xft_driver::LoadFontForRune(trune r, byte rune_width) {
  if (this->xtfont_n >= xtfont_no) {
    // font slots are full
    return NULL;
  }
  if (!this->xtfontmap) {
    // there's no map where to store the runes contained in a new font
    return NULL;
  }
  FcPattern *pattern = CreateFcPatternForRunes(TRunes(&r, 1));
  if (!pattern) {
    return NULL;
  }
  FcFontSet *fontset = CreateFcFontSet(pattern);
  // CreateFcFontSet() takes ownership of pattern only if successful
  if (!fontset) {
    FcPatternDestroy(pattern);
    return NULL;
  }
  XftFont *font = NULL;
  for (int i = 0; i < fontset->nfont; ++i) {
    FcPattern *fontset_i = fontset->fonts[i];
    FcCharSet *charset_i = NULL;
    FcResult result_i = FcPatternGetCharSet(fontset_i, FC_CHARSET, 0, &charset_i);
    if (result_i != FcResultMatch) {
      continue;
    }
    if (FcCharSetHasChar(charset_i, (FcChar32)r) != FcTrue) {
      continue;
    }
    font = TryLoadFont(pattern, fontset_i);
    bool first_try = true;
  again:
    if (!font) {
      continue;
    }
    if (font->charset && FcCharSetHasChar(font->charset, (FcChar32)r) == FcTrue) {
      const float rescale = AcceptFontOrShouldRescale(font, rune_width);
      if (rescale >= 0.95f && rescale <= 1.05f) {
        break; // accept font as-is
      }
      if (first_try && rescale > 0.0f) {
        // rescale font and retry
        font = RescaleFont(font, rescale);
        first_try = false;
        goto again;
      }
    }
    // trune is not present, or font is too large or too small
    XftFontClose(this->xdisplay, font);
    font = NULL;
  }
  FcFontSetDestroy(fontset);
  if (!font) {
    // negative cache: don't try again to open an XftFont for trune r,
    // by associating trune r to "no font"
    this->xtfontmap->try_emplace(r, xtfont_no);
    return NULL;
  }
  const byte font_index = this->xtfont_n++;
  this->xtfonts[font_index] = font;
  // always associate loaded font to trune r, without comparing their widths:
  // the font was selected exactly for such rune, and we want to remember the association
  this->xtfontmap->try_emplace(r, font_index);
  UpdateFontMap(font_index, rune_width);
  LogFont(font);
  return font;
}

float xft_driver::AcceptFontOrShouldRescale(XftFont *font, byte rune_width) const {

  const float ratio_x = font->max_advance_width / float(this->xwfont * rune_width);
  const float ratio_y = font->height / float(this->xhfont);
  // some CJK fonts have very large max_advance_width and height, be very tolerant with it
  const float max_ratio_x = rune_width * 1.25f;
  const float max_ratio_y = 0.8f + rune_width * 0.25f;
  if (ratio_x >= 0.90f && ratio_x <= max_ratio_x && ratio_y >= 0.90f && ratio_y <= max_ratio_y) {
    return 1.0f; // font looks ok
  }
  if (ratio_x >= 0.5f && ratio_x <= 2.0f && ratio_y >= 0.50f && ratio_y <= 2.0f) {
    const float ratio_aspect = ratio_x / ratio_y;
    if (ratio_aspect >= 0.667f && ratio_aspect <= 1.5f) {
      // tell caller to rescale font
      return 1.0f / sqrtf(ratio_x * ratio_y);
    }
  }
  // reject font
  return 0.0f;
}

XftFont *xft_driver::RescaleFont(XftFont *font, float rescale) const {

  FcPattern *pattern = FcPatternDuplicate(font->pattern);
  XftFontClose(this->xdisplay, font);
  if (!pattern) {
    return NULL;
  }
  FcPatternDel(pattern, FC_PIXEL_SIZE);
  FcPatternAddDouble(pattern, FC_PIXEL_SIZE, this->xpixelsize * rescale);
  font = XftFontOpenPattern(this->xdisplay, pattern);
  if (!font) {
    FcPatternDestroy(pattern);
  }
  return font;
}

TW_ATTR_HIDDEN void xft_driver::LogFont(XftFont *font) {
  if (!font) {
    return;
  }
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
  log(INFO) << "      loaded " << font->max_advance_width << "x" << font->height //
            << " font `" << fullname << "' pixelsize " << pixelsize              //
            << (bool(file) ? Chars(" file ") : Chars()) << file << "\n";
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
  /* this is sufficient for XftDrawString32 */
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
  ldat runes_n = 0;

  for (; len; x++, V++, oV++, len--) {
    const tcolor col = TCOLOR(*V);
    if (runes_n && (col != this->xcol || (ValidOldVideo && *V == *oV))) {
      DrawCells(x - runes_n, y, this->xcol, V - runes_n, runes_n);
      runes_n = 0;
    }
    if (!ValidOldVideo || *V != *oV) {
      if (!runes_n) {
        this->xcol = col;
      }
      runes_n++;
    }
  }
  if (runes_n) {
    DrawCells(x - runes_n, y, this->xcol, V - runes_n, runes_n);
  }
}

TW_ATTR_HIDDEN void xft_driver::DrawCell(dat x, dat y, tcolor col, tcell cell) {
  DrawCells(x, y, col, &cell, 1);
}

// draw the runes from cells[0...len-1] using specified tcolor
TW_ATTR_HIDDEN void xft_driver::DrawCells(dat x, dat y, tcolor col, const tcell *cells, ldat len) {
  if (len <= 0) {
    return;
  }
  SetColors(col);

  xft_render render(*this);

  render.DrawCells(x, y, cells, len);
}

TW_ATTR_HIDDEN XftFont *xft_driver::FindOrLoadFontForRune(trune r, byte rune_width) {
  if (!xtfontmap) {
    return NULL;
  }
  const byte *addr = xtfontmap->find(r);
  if (addr) {
    const byte font_index = *addr;
    if (font_index < xtfont_no) {
      return xtfonts[font_index];
    }
    // font_index == xtfont_no means "font for trune r was searched and not found"
    return NULL;
  }
  return LoadFontForRune(r, rune_width);
}

TW_ATTR_HIDDEN bool xft_driver::InitFontMap() {
  xtfontmap = mem::alloc<TxFontMap>();
  if (xtfontmap) {
    new (xtfontmap) TxFontMap(); // placement new
    return true;
  }
  return false;
}

TW_ATTR_HIDDEN void xft_driver::UpdateFontMap(byte font_index, byte font_width) {
  XftFont *font = this->xtfonts[font_index];
  const FcCharSet *charset;
  if (font && (charset = font->charset)) {
    UpdateFontMap(font_index, font_width, charset);
  }
}

TW_ATTR_HIDDEN void xft_driver::UpdateFontMap(byte font_index, byte font_width,
                                              const FcCharSet *charset) {
  FcChar32 map[FC_CHARSET_MAP_SIZE];
  FcChar32 next;
  FcChar32 page = FcCharSetFirstPage(charset, map, &next);
  while (page != FC_CHARSET_DONE) {
    for (unsigned i = 0; i < FC_CHARSET_MAP_SIZE; ++i) {
      FcChar32 bits = map[i];
      for (unsigned j = 0; bits && j < 32; ++j) {
        if (bits & 1) {
          const trune r = page + i * 32 + j;
          // only accept trunes that have a display_width equal to font_width
          const byte rune_width = Tutf_codepoint_display_width(r);
          if (rune_width == font_width || (rune_width == 0 && font_width == 1)) {
            xtfontmap->try_emplace(r, font_index);
          }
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
