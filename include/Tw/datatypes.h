#ifndef TW_DATATYPES_H
#define TW_DATATYPES_H

#include <Tw/inttypes.h>
#include <Tw/tbool.h>
#include <Tw/tcell.h>
#include <Tw/timevalue.h>

#define TW_NOID ((uldat)0)
#define TW_BADID ((uldat) - 1)
#define TW_NOFD (-1)
#define TW_NOSLOT TW_MAXULDAT

#define TW_DECL_MAGIC(id)                                                                          \
  static byte id[10 + sizeof(uldat)] = {                                                           \
      10 + sizeof(uldat), sizeof(byte), sizeof(udat),  sizeof(uldat), sizeof(tcolor),              \
      sizeof(topaque),    sizeof(tany), sizeof(trune), sizeof(tcell), 0}

#endif /* TW_DATATYPES_H */
