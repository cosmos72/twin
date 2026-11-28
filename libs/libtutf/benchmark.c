/*
 *
 *  Copyright (C) 2002 by Massimiliano Ghilardi
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 */

#define _GNU_SOURCE

#include <Tutf/Tutf.h>

#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <wchar.h>

int main(int argc, char *argv[]) {
  struct timespec t1, t2;
  const trune r = argc > 1 ? strtoul(argv[1], NULL, 0) : 0;
  unsigned i;
  (void)clock_gettime(CLOCK_MONOTONIC, &t1);
  for (i = 1000000000; i != 0; i--) {
#if 1
    (void)Tutf_codepoint_display_width(r);
#else
    (void)wcwidth(r);
#endif
  }
  (void)clock_gettime(CLOCK_MONOTONIC, &t2);

  time_t s = t2.tv_sec - t1.tv_sec;
  long ns = (long)t2.tv_nsec - (long)t1.tv_nsec;
  if (ns < 0) {
    s--;
    ns += 1000000000;
  }
  printf("%ld.%09ld ns per call\n", (long)s, (long)ns);
}