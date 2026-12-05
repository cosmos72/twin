
#ifndef TWIN_STL_HASH_H
#define TWIN_STL_HASH_H

#include <cstddef>

/**
 * minimal reimplementation of C++11 std::hash<KEY>
 * user-defined specializations are allowed and encouraged.
 */
template <class KEY> class Hash {
public:
  size_t operator()(const KEY &key) const {
    return static_cast<size_t>(key);
  }
};

#endif /* TWIN_STL_HASH_H */
