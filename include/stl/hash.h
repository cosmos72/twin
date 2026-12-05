
#ifndef TWIN_STL_HASH_H
#define TWIN_STL_HASH_H

#include "stl/type_traits.h" // is_integral<T>

#include <cstddef>

/**
 * minimal reimplementation of C++11 std::hash<KEY>
 * user-defined specializations are allowed and encouraged.
 */
template <class KEY> class Hash;

template <class KEY> class Hash : private is_integral<KEY>::type {
public:
  size_t operator()(const KEY &key) const {
    const size_t offset = sizeof(size_t) >= 8 ? 0xcbf29ce484222325ull : 0x811c9dc5ul;
    const size_t prime = sizeof(size_t) >= 8 ? 0x00000100000001b3ull : 0x01000193ul;

    return (offset ^ key) * prime;
  }
};

#endif /* TWIN_STL_HASH_H */
