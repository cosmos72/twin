/* Copyright (C) 2000-2020 by Massimiliano Ghilardi
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 */
#ifndef TWIN_STL_ARRAY_H
#define TWIN_STL_ARRAY_H

#include "stl/span.h"
#include "stl/mem.h"

#include <new> // new (addr) T

// fixed-size array of arbitrary type T, with one constraint:
// T must have a copy constructor
template <class T> class Array : protected Span<T> {
private:
  typedef Span<T> Base;

  // do not implement. reason: any allocation failure would not be visible
  Array<T> &operator=(const Array<T> &other); // = delete;

protected:
  using Base::data_;
  using Base::size_;

  bool init(size_t n, const T &initial_value) NOTHROW {
    data_ = mem::alloc<T>(n);
    if (n && !data_) {
      // mem::alloc() failed
      return false;
    }
    for (size_t i = 0; i < n; ++i) {
      new (data() + i) T(initial_value); // placement new
    }
    size_ = n;
    return true;
  }

  bool init(size_t n, const T *array) NOTHROW {
    data_ = mem::alloc<T>(n);
    if (n && !data_) {
      // mem::alloc() failed
      return false;
    }
    for (size_t i = 0; i < n; ++i) {
      new (data() + i) T(array[i]); // placement new
    }
    size_ = n;
    return true;
  }

  void destroy() NOTHROW {
    if (data_ != NULL) {
      for (size_t i = 0; i < size_; ++i) {
        data()[i].~T();
      }
      mem::free(data());
      data_ = NULL;
    }
    size_ = 0;
  }

public:
  typedef size_t size_type;
  typedef ptrdiff_t difference_type;
  typedef T value_type;
  typedef T &reference;
  typedef T *pointer;
  typedef T *iterator;
  typedef const T &const_reference;
  typedef const T *const_pointer;
  typedef const T *const_iterator;

  CONSTEXPR Array() NOTHROW : Base() {
  }
  // allocate a copy of array and store it in this Vector
  Array(const T *array, size_t n) NOTHROW : Base() {
    init(n, array);
  }

  // all one-argument constructors are explicit because they allocate,
  // thus they mail fail => we require users to explicitly invoke them.
  explicit Array(size_t n, const T &initial_value = T()) NOTHROW : Base() {
    init(n, initial_value);
  }
  template <size_t N> explicit Array(const T (&array)[N]) NOTHROW : Base() {
    init(array, N - 1);
  }
  explicit Array(const View<T> &other) NOTHROW : Base() {
    init(other.size(), other.data());
  }
  explicit Array(const Span<T> &other) NOTHROW : Base() {
    init(other.size(), other.data());
  }
  explicit Array(const Array<T> &other) NOTHROW : Base() {
    init(other.size(), other.data());
  }
  ~Array() NOTHROW {
    destroy();
  }

  bool fail() const NOTHROW {
    return data_ == NULL;
  }
  using Base::begin;
  // using Base::copy;
  using Base::data;
  using Base::empty;
  using Base::end;
  using Base::operator[];
  using Base::operator bool;
  using Base::operator==;
  using Base::operator!=;
  using Base::pop_back;
  using Base::size;
  using Base::span;
  using Base::view;

  void swap(Array &other) NOTHROW {
    mem::swap(data_, other.data_);
    mem::swap(size_, other.size_);
  }

  /// \return pointer to internal data and transfer its ownership to the caller.
  /// After this method returns, caller owns the returned data and must invoke FreeMem() on it
  /// when no longer needed.
  /// After this method returns, the vector will be empty.
  T *release() NOTHROW {
    T *ptr = data();
    data_ = NULL;
    size_ = 0;
    return ptr;
  }
};

template <class T> void View<T>::ref(const Array<T> &other) NOTHROW {
  data_ = other.data();
  size_ = other.size();
}

template <class T> void Span<T>::ref(Array<T> &other) NOTHROW {
  data_ = other.data();
  size_ = other.size();
}

template <class T> void swap(Array<T> &left, Array<T> &right) NOTHROW {
  left.swap(right);
}

#endif /* TWIN_STL_ARRAY_H */
