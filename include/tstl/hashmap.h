
#ifndef TSTL_HASHMAP_H
#define TSTL_HASHMAP_H

#include <tstl/hash.h>
#include <tstl/array.h>
#include <tstl/power2.h>
#include <tstl/mem.h>
#include <Tw/inttypes.h> // byte

#include <utility> // std::pair<T1,T2>
#include <new>     // new (addr) T

// dynamically resizeable hashmap KEY -> VALUE, with two constraints:
// 1. Hash<KEY> must be a valid hashing function
// 2. KEY instances must be comparable with operator==
template <class KEY, class VALUE> class Hashmap {

  enum { EMPTY = 0, PRESENT = 1, DELETED = 2, REP = 16 };

public:
  typedef KEY key_type;
  typedef VALUE mapped_type;
  typedef size_t size_type;
  typedef std::pair<VALUE *, bool> insert_result_type;

  explicit Hashmap(size_type bucket_count = REP) NOTHROW //
      : chunks_(ceil_power2(bucket_count / REP)),
        size_(0),
        max_load_factor_(0.5f),
        fail_(false) {
  }

  Hashmap(const Hashmap &other) NOTHROW //
      : chunks_(),
        size_(0),
        max_load_factor_(other.max_load_factor_),
        fail_(false) {

    if (chunks_.init(other.chunks_)) {
      size_ = other.size();
    } else {
      fail_ = true; // allocation failed
    }
  }

  ~Hashmap() NOTHROW {
    clear();
  }

  void swap(Hashmap &other) NOTHROW {
    if (this != &other) {
      mem::swap(chunks_, other.chunks_);
      mem::swap(size_, other.size_);
      mem::swap(max_load_factor_, other.max_load_factor_);
    }
  }

  size_type size() const NOTHROW {
    return size_;
  }

  bool empty() const NOTHROW {
    return size_ == 0;
  }

  size_type bucket_count() const NOTHROW {
    return chunks_.size() * REP;
  }

  float load_factor() const NOTHROW {
    return float(size_) / float(bucket_count());
  }

  float max_load_factor() const NOTHROW {
    return max_load_factor_;
  }

  void max_load_factor(float load_factor) NOTHROW {
    if (load_factor > 0.0f and load_factor < 1.0f) {
      max_load_factor_ = load_factor;
    }
  }

  VALUE *find(const KEY &key) NOTHROW {
    const size_type bucket_n = bucket_count();
    size_type index = first_index(key, bucket_n);
    const size_type max_retry = chunks_[index / REP].max_retry_;
    for (size_type retry = 0; retry < max_retry; retry++) {
      index = next_index(index, retry, bucket_n);
      Chunk &chunk = chunks_[index / REP];
      const unsigned offset = index & (REP - 1);
      switch (chunk.flag_[offset]) {
      case EMPTY:
        return NULL;
      case PRESENT:
        if (key == chunk.key_[offset]) {
          return &chunk.value_[offset];
        }
        /*FALLTHROUGH*/
      case DELETED:
      default:
        continue;
      }
    }
    return NULL;
  }

  const VALUE *find(const KEY &key) const NOTHROW {
    return const_cast<Hashmap *>(this)->find(key);
  }

  bool contains(const KEY &key) const NOTHROW {
    return find(key) != NULL;
  }

  /// if key was not present, return pointer to inserted value and true,
  /// otherwise return pointer to value corresponding to existing key and false.
  insert_result_type try_emplace(const KEY &key, const VALUE &value) NOTHROW {
    maybe_rehash();
    insert_result_type ret = insert_no_rehash(chunks_, key, value);
    if (ret.second) {
      ++size_;
    }
    return ret;
  }

  /// @return true if key was present, otherwise false
  bool erase(const KEY &key) NOTHROW {
    const size_type bucket_n = bucket_count();
    size_type index = first_index(key, bucket_n);
    const size_type max_retry = chunks_[index / REP].max_retry_;
    for (size_type retry = 0; retry < max_retry; retry++) {
      index = next_index(index, retry, bucket_n);
      Chunk &chunk = chunks_[index / REP];
      const unsigned offset = index & (REP - 1);
      switch (chunk.flag_[offset]) {
      case EMPTY:
        return false; // key not found
      case PRESENT:
        if (key == chunk.key_[offset]) {
          --size_;
          chunk.delete_node(offset, DELETED);
          return true;
        }
        /*FALLTHROUGH*/
      case DELETED:
      default:
        continue;
      }
    }
    return false; // key not found
  }

  void clear() NOTHROW {
    clear_chunks(chunks_);
    size_ = 0;
    fail_ = false;
  }

private:
  static size_type first_index(const KEY &key, size_type count) NOTHROW {
    Hash<KEY> hasher;
    return hasher(key) & (count - 1);
  }

  static size_type next_index(size_type index, size_type retry, size_type bucket_n) NOTHROW {
    return (index + retry) & (bucket_n - 1);
  }

  class Chunk {
  public:
    unsigned char flag_[REP];
    KEY key_[REP];
    VALUE value_[REP];
    size_type max_retry_;

    Chunk() NOTHROW {
      std::memset(flag_, EMPTY, sizeof(flag_));
      max_retry_ = 0;
    }

    ~Chunk() NOTHROW {
      clear_nodes();
    }

    void clear_nodes() NOTHROW {
      for (unsigned i = 0; i < REP; ++i) {
        delete_node(i, EMPTY);
      }
      max_retry_ = 0;
    }

    void delete_node(unsigned i, byte flag) NOTHROW {
      if (i < REP) {
        switch (flag_[i]) {
        case PRESENT:
          value_[i].~VALUE();
          key_[i].~KEY();
          /*FALLTHROUGH*/
        case DELETED:
          flag_[i] = flag;
          break;
        case EMPTY:
        default:
          break;
        }
      }
    }

    insert_result_type create_node(unsigned i, const KEY &key, const VALUE &value) NOTHROW {
      // if (i < REP && flag_[i] != PRESENT)
      new (&key_[i]) KEY(key);       // placement new
      new (&value_[i]) VALUE(value); // placement new
      flag_[i] = PRESENT;
      return std::make_pair(&value_[i], true);
    }
  };

  static void clear_chunks(Array<Chunk> &chunks) NOTHROW {
    for (size_type i = 0; i < chunks.size(); ++i) {
      chunks[i].clear_nodes();
    }
  }

  /// @return > 0 if rehashed, 0 if no rehash was needed, < 0 on error
  int maybe_rehash() NOTHROW {
    if (float(size_ + 1) > float(bucket_count()) * max_load_factor_) {
      return rehash();
    }
    return 0;
  }

  /// @return > 0 if rehashed, < 0 on error
  int rehash() NOTHROW {
    const size_type bucket_n = bucket_count() << 1;
    if (bucket_n == 0) {
      fail_ = true; // overflow: bucket count is already largest power of 2
      return -1;
    }
    const size_type chunk_n = bucket_n / REP;
    Array<Chunk> chunks(chunk_n);
    if (chunks.size() != chunk_n) {
      fail_ = true;
      return -1; // allocation failed
    }
    for (size_type i = 0; i < chunks_.size(); ++i) {
      Chunk &chunk = chunks_[i];
      for (size_type j = 0; j < REP; ++j) {
        (void)insert_no_rehash(chunks, chunk.key_[j], chunk.value_[j]);
      }
    }
    chunks_.swap(chunks);
    return 1;
  }

  /// if key was not present, return pointer to inserted value and true,
  /// otherwise return pointer to value corresponding to existing key and false.
  ///
  /// if key was NOT present, always succeeds under the preconditions:
  /// 1. size() is a power of 2
  /// 2. size() < bucket_count()
  /// because triangular numbers generated by next_index() visit all buckets in 0 ... size()-1
  static insert_result_type insert_no_rehash(Array<Chunk> &chunks, const KEY &key,
                                             const VALUE &value) NOTHROW {
    const size_type bucket_n = chunks.size() * REP;
    size_type index = first_index(key, bucket_n);
    size_type &max_retry = chunks[index / REP].max_retry_;
    for (size_type retry = 0; retry < bucket_n; retry++) {
      index = next_index(index, retry, bucket_n);
      Chunk &chunk = chunks[index / REP];
      const unsigned offset = index & (REP - 1);
      if (chunk.flag_[offset] == PRESENT) {
        if (chunk.key_[offset] == key) {
          return std::make_pair(&chunk.value_[offset], false);
        }
        continue;
      }
      if (max_retry <= retry) {
        max_retry = retry + 1;
      }
      return chunk.create_node(offset, key, value);
    }
    assert(false); // never reached, see docstring for reason
    return std::make_pair((VALUE *)0, false);
  }

private:
  Array<Chunk> chunks_;
  size_type size_;
  float max_load_factor_;
  bool fail_;
};

#endif /* TSTL_HASHMAP_H */
