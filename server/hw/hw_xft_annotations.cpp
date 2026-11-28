
/* suggested by ChatGPT */

XftFont *open_terminal_font(Display *dpy, int screen, const char *family, double pixel_size) {
  FcPattern *pattern = FcPatternCreate();
  if (!pattern)
    return NULL;

  FcPatternAddString(pattern, FC_FAMILY, (const FcChar8 *)family);
  FcPatternAddInteger(pattern, FC_SPACING, FC_MONO);
  FcPatternAddDouble(pattern, FC_PIXEL_SIZE, pixel_size);
  FcPatternAddInteger(pattern, FC_WEIGHT, FC_WEIGHT_REGULAR);
  FcPatternAddInteger(pattern, FC_SLANT, FC_SLANT_ROMAN);

  FcResult result;
  FcPattern *match = XftFontMatch(dpy, screen, pattern, &result);
  FcPatternDestroy(pattern);
  if (!match || result != FcResultMatch) {
    if (match) {
      FcPatternDestroy(match);
    }
    return NULL;
  }
  /* XftFontOpenPattern() takes ownership of FcPattern *match */
  XftFont *font = XftFontOpenPattern(dpy, match);
  if (!font) {
    FcPatternDestroy(match);
  }
  return font;
}

/*
The example uses pixel size rather than point size because terminal geometry is generally calculated
in pixels. Which Fontconfig properties matter?

Property        Recommendation       Reason

FC_FAMILY     User-selected family   Font preference
FC_SPACING    FC_MONO                Prefer monospaced fonts
FC_PIXEL_SIZE Desired pixel size     Consistent terminal sizing
FC_WEIGHT     FC_WEIGHT_REGULAR      Normal text
FC_SLANT      FC_SLANT_ROMAN         Non-italic text

A few additional considerations:

    FC_CHARCELL is another possible spacing constraint, but FC_MONO is generally the better default.
    Character-cell fonts are a more restrictive category.

    Don't set FC_WIDTH unnecessarily. It can interfere with font matching.

    Don't hardcode FC_FILE or FC_INDEX unless you explicitly want to bypass normal font selection.

    Don't assume that a font's monospaced classification guarantees identical glyph advances for
every Unicode character.

Terminal-specific considerations

For a production terminal emulator, I'd also recommend:

    Fallback fonts: A single XftFont will not necessarily cover all Unicode characters.
    Use XftCharExists() or XftCharIndex() to detect missing glyphs and resolve additional fonts for
them.

    Cell width: Determine your cell width from the font's measured glyph advances, not
max_advance_width blindly. Commonly, terminals use the advance of ' ' or '0' as the reference.

    Bold and italic: Open separate font instances using FC_WEIGHT_BOLD and FC_SLANT_ITALIC,
    rather than relying on synthetic styling.

    Font size changes: Reopen fonts when the pixel size changes,
    and recalculate cell dimensions and baseline metrics.

One subtlety: XftFontOpenPattern() takes ownership of the matched pattern on success.
If it fails, destroy the matched pattern yourself.

My recommendation: Start with the five properties in the example.
They provide a good balance between predictable terminal typography and allowing Fontconfig to do
its job. You can add hinting, antialiasing, and other rendering preferences separately rather than
unnecessarily constraining font matching.
*/
