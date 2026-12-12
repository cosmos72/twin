#ifndef TW_TRGB_H
#define TW_TRGB_H

#include <Tw/autoconf.h> /* TW_HAVE_STDINT_H */

#ifdef TW_HAVE_STDINT_H
#include <stdint.h> /* uint32_t */
#endif

#if defined(UINT32_MAX) || defined(uint32_t)
typedef uint32_t trgb;
#else
typedef unsigned int trgb;
typedef char[(trgb)-1 >= 0xFFFFFFFFu ? 1 : -1] trgb_is_atleast_32bit;
#endif

#define TRGB0 ((trgb)0)
#define TRGB_MAX ((trgb)0xffffff)
/* intentionally invalid trgb: is > TRGB_MAX */
#define TRGB_BAD ((trgb)~0)

/**
 * these could become TW_INLINE functions,
 * but they would no longer be usable in constant initialization.
 */
#define TRGB(red, green, blue)                                                                     \
  ((trgb)(((trgb)(byte)(red) << 16) | ((trgb)(byte)(green) << 8) | (trgb)(byte)(blue)))
#define TRGBE(red, green, blue, effects)                                                           \
  ((trgb)(((trgb)(byte)(effects) << 24)((trgb)(byte)(red) << 16) | ((trgb)(byte)(green) << 8) |    \
          (trgb)(byte)(blue)))
#define TEFFECTS(rgb) ((byte)((trgb)(rgb) >> 24))
#define TRED(rgb) ((byte)((trgb)(rgb) >> 16))
#define TGREEN(rgb) ((byte)((trgb)(rgb) >> 8))
#define TBLUE(rgb) ((byte)(trgb)(rgb))

#endif /* TW_DATATYPES_H */
