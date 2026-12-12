#ifndef TW_TCOLOR_H
#define TW_TCOLOR_H

#include <Tw/compiler.h> /* TW_INLINE */
#include <Tw/trgb.h>

#ifdef __cplusplus
#include <Tw/autoconf.h> /* TW_HAVE_STRING_H */
#ifdef TW_HAVE_STRING_H
#include <string.h> /* memcmp() */

#endif /* TW_HAVE_STRING_H */
#endif /* __cplusplus */

typedef struct {
  trgb fg;
  trgb bg;
} tcolor;

/* tcolor constructor from foreground, background */
TW_INLINE tcolor TCOL(trgb fg, trgb bg) {
  tcolor ret = {fg, bg};
  return ret;
}

#define TCOL0 TCOL(TRGB0, TRGB0)
/* intentionally invalid tcolor: fg and bg are > TRGB_MAX */
#define TCOLOR_BAD TCOL(TRGB_BAD, TRGB_BAD)

#define TCOLFG(col) ((col).fg)
#define TCOLBG(col) ((col).bg)

#ifdef __cplusplus
TW_INLINE bool operator==(tcolor col1, tcolor col2) {
  return memcmp(&col1, &col2, sizeof(tcolor)) == 0; /* gcc/clang optimize this */
}
TW_INLINE bool operator!=(tcolor col1, tcolor col2) {
  return !(col1 == col2);
}
#endif /* __cplusplus */

#endif /* TW_TCOLOR_H */
