#ifndef TW_TCOLOR_H
#define TW_TCOLOR_H

#include <Tw/trgb.h>

typedef struct {
  trgb fg;
  trgb bg;
} tcolor;

#ifdef __cplusplus
extern "C" {
#endif
/* tcolor constructor from foreground, background */
TW_INLINE tcolor TCOL(trgb fg, trgb bg) {
  tcolor ret = {fg, bg};
  return ret;
}
#ifdef __cplusplus
} /* extern "C" */
#endif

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
