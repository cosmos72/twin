/* Copyright (C) 2022 by Massimiliano Ghilardi
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 */
#ifndef TWIN_STL_TYPE_TRAITS_H
#define TWIN_STL_TYPE_TRAITS_H

#include "Tw/autoconf.h" /* TW_HAVE*LONG_LONG_INT */

/* replacement for std::integral_constant that does not require C++11 */

template <class T, T v> /**/
struct integral_constant {
  typedef T value_type;
  typedef integral_constant<T, v> type;

  static const T value = v;
  operator T() const {
    return v;
  }
};

typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

/* replacement for std::conditional that does not require C++11 */

template <bool CONDITION, class TYPE_IF_TRUE, class TYPE_IF_FALSE> /**/
struct conditional {
  typedef TYPE_IF_TRUE type;
};

template <class TYPE_IF_TRUE, class TYPE_IF_FALSE>
struct conditional<false, TYPE_IF_TRUE, TYPE_IF_FALSE> {
  typedef TYPE_IF_FALSE type;
};

/* replacement for std::is_integral that does not require C++11 */
template <class T> struct is_integral {};

template <> struct is_integral<char> : public true_type {};
template <> struct is_integral<signed char> : public true_type {};
template <> struct is_integral<unsigned char> : public true_type {};

template <> struct is_integral<short> : public true_type {};
template <> struct is_integral<int> : public true_type {};
template <> struct is_integral<long> : public true_type {};

template <> struct is_integral<unsigned short> : public true_type {};
template <> struct is_integral<unsigned int> : public true_type {};
template <> struct is_integral<unsigned long> : public true_type {};

#ifdef TW_HAVE_LONG_LONG_INT
template <> struct is_integral<long long> : public true_type {};
#endif
#ifdef TW_HAVE_UNSIGNED_LONG_LONG_INT
template <> struct is_integral<unsigned long long> : public true_type {};
#endif

#endif /* TWIN_STL_TYPE_TRAITS_H */
