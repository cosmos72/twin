#ifndef TW_TCELL_H
#define TW_TCELL_H

#include <Tw/tcolor.h>
#include <Tw/trune.h>

typedef struct {
  trune rune;
  tcolor color;
} tcell;

#ifdef __cplusplus
extern "C" {
#endif

/* tcell constructor from color, rune */
TW_INLINE tcell TCELL(tcolor col, trune rune) {
  tcell ret = {rune, col};
  return ret;
}
#define TCELL0 TCELL(TCOL0, TRUNE0)
/* intentionally invalid tcell: rune is > TRUNE_MAX, fg and bg are > TRGB_MAX */
#define TCELL_BAD TCELL(TCOLOR_BAD, TRUNE_BAD);

#define TCOLOR(cell) ((cell).color)
#define TRUNE(cell) ((cell).rune)

#ifdef __cplusplus
} /* extern "C" */

TW_INLINE bool operator==(const tcell &cell1, const tcell &cell2) {
  return (cell1.rune == cell2.rune) & (cell1.color == cell2.color); /* gcc/clang optimize this */
}
TW_INLINE bool operator!=(const tcell &cell1, const tcell &cell2) {
  return !(cell1 == cell2);
}
#endif

#endif /* TW_TCELL_H */
