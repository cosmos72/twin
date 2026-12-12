/*
 *  Tw/inttypes.h  -- integer datatypes for twin and libtw
 *
 *  Copyright (C) 1999-2026 by Massimiliano Ghilardi
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 */

#ifndef TW_INTTYPES_H
#define TW_INTTYPES_H

#ifndef TW_AUTOCONF_H
#include <Tw/autoconf.h>
#endif

#if defined(TW_HAVE_STDDEF_H)
#include <stddef.h> /* size_t */
#endif

/* integer datatypes */
typedef signed char sbyte;
typedef unsigned char byte;
typedef signed short dat;
typedef unsigned short udat;
typedef signed int ldat;
typedef unsigned int uldat;

/* tobj, topaque, tany */
typedef uldat tobj;
typedef size_t topaque;
typedef size_t tany;

#endif /* TW_INTTYPES_H */
