
#ifndef TSTL_HASH_H
#define TSTL_HASH_H

#include <tstl/type_traits.h> // is_integral<T>
#include <tstl/macros.h>      // NOTHROW

#include <cstddef>

/**
 * minimal reimplementation of C++11 std::hash<KEY>
 * user-defined specializations are allowed and encouraged.
 */
template <class KEY> class Hash;

template <class KEY> class Hash : private is_integral<KEY>::type {
public:
  size_t operator()(const KEY &key) const NOTHROW {
    const size_t offset = sizeof(size_t) >= 8 ? 0xcbf29ce484222325ull : 0x811c9dc5ul;
    const size_t prime = sizeof(size_t) >= 8 ? 0x00000100000001b3ull : 0x01000193ul;

    size_t h = (offset ^ key) * prime;
    return h ^ (sizeof(size_t) >= 8 ? h >> 32 : h >> 16);
  }
};

#endif /* TSTL_HASH_H */
