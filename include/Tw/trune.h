#ifndef TW_TRUNE_H
#define TW_TRUNE_H

#include <Tw/autoconf.h> /* TW_HAVE_STDINT_H */
#include <Tw/compiler.h> /* TW_INLINE */

#ifdef TW_HAVE_STDINT_H
#include <stdint.h> /* uint32_t, UINT32_MAX */
#endif

#if defined(UINT32_MAX) || defined(uint32_t)
typedef uint32_t trune;
#else
typedef unsigned int trune;
typedef char[(trune)-1 >= 0xFFFFFFFFu ? 1 : -1] trune_is_atleast_32bit;
#endif

#define TRUNE0 ((trune)0)

/**
 * highest Unicode codepoint is 0x10ffff. Also reserve space for:
 *   fullwidth codepoints tagged "wide, left  half" in 0x110000 ... 0x14ffff
 *   fullwidth codepoints tagged "wide, right half" in 0x150000 ... 0x18ffff
 */
#define TRUNE_NARROW_MAX ((trune)0x10ffff)
#define TRUNE_WIDE_LEFT_MIN ((trune)0x110000)
#define TRUNE_WIDE_LEFT_MAX ((trune)0x14ffff)
#define TRUNE_WIDE_RIGHT_MIN ((trune)0x150000)
#define TRUNE_WIDE_RIGHT_MAX ((trune)0x18ffff)
#define TRUNE_MAX /*      */ TRUNE_WIDE_RIGHT_MAX

/* intentionally invalid trune: is > TRUNE_MAX */
#define TRUNE_BAD ((trune)0xFFFFFFFFu)

#ifdef __cplusplus
extern "C" {
#endif

TW_INLINE bool trune_is_valid(trune rune) {
  return rune >= 32 && rune < TRUNE_MAX + 1;
}
TW_INLINE bool trune_is_narrow(trune rune) {
  return rune >= 32 && rune < TRUNE_NARROW_MAX + 1;
}
TW_INLINE bool trune_is_wide(trune rune) {
  return rune >= TRUNE_WIDE_LEFT_MIN;
}
TW_INLINE bool trune_is_wide_left(trune rune) {
  return rune >= TRUNE_WIDE_LEFT_MIN && rune < TRUNE_WIDE_LEFT_MAX + 1;
}
TW_INLINE bool trune_is_wide_right(trune rune) {
  return rune >= TRUNE_WIDE_RIGHT_MIN;
}
TW_INLINE trune trune_to_wide_left(trune rune) {
  return rune + TRUNE_WIDE_LEFT_MIN;
}
TW_INLINE trune trune_to_wide_right(trune rune) {
  return rune + TRUNE_WIDE_RIGHT_MIN;
}
TW_INLINE trune trune_wide_to_utf32(trune rune) {
  return (rune - 0x10000) & ~0xFFFC0000u;
}
TW_INLINE unsigned char trune_display_width(trune rune) {
  if (rune < TRUNE_WIDE_LEFT_MIN) {
    return (unsigned char)(rune >= 32);
  }
  return 2;
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* TW_TRUNE_H */
