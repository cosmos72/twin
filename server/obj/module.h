/*
 *  module.h  --  declare server class Smodule
 *
 *  Copyright (C) 1993-2019 by Massimiliano Ghilardi
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 */

#ifndef TWIN_MODULE_H
#define TWIN_MODULE_H

#include "obj/fwd.h"
#include "obj/fn.h"
#include "obj/obj.h"

#include <Tw/datatypes.h>
#include <tstl/string.h>

/* Tmodule */

class SmoduleFn {
public:
  /* Tmodule */
  bool (*DlOpen)(Tmodule);
  void (*DlClose)(Tmodule);
};

class Smodule : public Sobj {
public:
  Tmodule Prev, Next; /* siblings in the same All */
  Tall All;
  /* Tmodule */
  uldat Used;
  String Name;
  void *Handle;
  bool (*DoInit)(Tdisplay);

  static Tmodule Create(Chars name);
  Tmodule Init(Chars name);

  /* Tobj */
  virtual void Delete() OVERRIDE;
  virtual void Remove() OVERRIDE;

  /* Tmodule */
  void Insert(Tall parent, Tmodule prev, Tmodule next);

  bool DlOpen() {
    return Fn_Tmodule->DlOpen(this);
  }
  void DlClose() {
    Fn_Tmodule->DlClose(this);
  }
};

#endif /* TWIN_MODULE_H */
