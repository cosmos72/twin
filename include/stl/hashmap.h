
#ifndef TWIN_STL_HASHMAP_H
#define TWIN_STL_HASHMAP_H

#include "stl/hash.h"
#include "stl/vector.h"
#include "stl/power2.h"
#include "stl/mem.h"

#include <new> // new (addr) T

// dynamically resizeable hashmap KEY -> VALUE, with two constraints:
// 1. Hash<KEY> must be a valid hashing function
// 2. KEY instances must be comparable with ==
template <class KEY, class VALUE> class Hashmap {
public:
  typedef KEY key_type;
  typedef VALUE mapped_type;
  typedef size_t size_type;

public:
  explicit Hashmap(size_type bucket_count = 16)
      : buckets_(ceil_power2(bucket_count)), size_(0), max_load_factor_(0.75f) {
  }

  Hashmap(const Hashmap &other)
      : buckets_(other.buckets_.size()), size_(0), max_load_factor_(other.max_load_factor_) {

    if (buckets_.size() != other.buckets_.size()) {
      return; // allocation failed
    }
    for (size_type i = 0; i < other.buckets_.size(); ++i) {
      Node *node = other.buckets_[i];
      while (node) {
        (void)try_emplace(node->key, node->value);
        node = node->next;
      }
    }
  }

  ~Hashmap() {
    destroy_nodes(buckets_);
  }

  void swap(Hashmap &other) {
    if (this == &other) {
      return;
    }
    buckets_.swap(other.buckets_);

    size_type tmp_size = size_;
    size_ = other.size_;
    other.size_ = tmp_size;

    float tmp_load = max_load_factor_;
    max_load_factor_ = other.max_load_factor_;
    other.max_load_factor_ = tmp_load;
  }

  size_type size() const {
    return size_;
  }

  bool empty() const {
    return size_ == 0;
  }

  size_type bucket_count() const {
    return buckets_.size();
  }

  float load_factor() const {
    return float(size_) / float(buckets_.size());
  }

  void max_load_factor(float value) {
    if (value > 0.0f) {
      max_load_factor_ = value;
    }
  }

  float max_load_factor() const {
    return max_load_factor_;
  }

  VALUE *find(const KEY &key) {
    size_type index = bucket_index(key, buckets_.size());
    Node *node = buckets_[index];
    while (node) {
      if (key == node->key) {
        return &node->value;
      }
      node = node->next;
    }
    return NULL;
  }

  const VALUE *find(const KEY &key) const {
    return const_cast<Hashmap *>(this)->find(key);
  }

  bool contains(const KEY &key) const {
    return find(key) != NULL;
  }

  /// @return pointer to inserted value if inserted, otherwise NULL
  VALUE *try_emplace(const KEY &key, const VALUE &value) {
    size_type index = bucket_index(key, buckets_.size());
    Node *node = buckets_[index];
    while (node) {
      if (key == node->key) {
        return NULL; // key is already present
      }
      node = node->next;
    }
    if (maybe_rehash() > 0) {
      index = bucket_index(key, buckets_.size());
    }
    node = create_node(key, value);
    if (!node) {
      return NULL; // allocation failed
    }
    node->next = buckets_[index];
    buckets_[index] = node;
    ++size_;
    return &node->value;
  }

  bool erase(const KEY &key) {
    size_type index = bucket_index(key, buckets_.size());
    Node **addr = &buckets_[index];
    Node *node;

    while ((node = *addr) != NULL) {
      if (key == node->key) {
        *addr = destroy_node(node);
        --size_;
        return true;
      }
      addr = &node->next;
    }
    return false;
  }

  void clear() {
    destroy_nodes(buckets_);
    size_ = 0;
  }

  void reserve(size_type count) {
    size_type required = size_type(float(count) / max_load_factor_) + 1;

    if (required > buckets_.size()) {
      rehash(required);
    }
  }

private:
  struct Node {
    const KEY key;
    VALUE value;
    Node *next;

    Node(const KEY &k, const VALUE &v, Node *n) : key(k), value(v), next(n) {
    }
  };

  static size_type bucket_index(const KEY &key, size_type count) {
    Hash<KEY> hasher;
    return hasher(key) & (count - 1);
  }

  static Node *create_node(const KEY &key, const VALUE &value) {
    Node *n = mem::alloc<Node>(1);
    return n ? new (n) Node(key, value, NULL) : n;
  }

  /// @return node->next
  static Node *destroy_node(Node *node) {
    if (node) {
      Node *next = node->next;
      node->~Node();
      mem::free(node);
      return next;
    }
    return node;
  }

  static void destroy_nodes(Vector<Node *> &buckets) {
    for (size_type i = 0; i < buckets.size(); ++i) {
      Node *node = buckets[i];
      while (node) {
        node = destroy_node(node);
      }
      buckets[i] = NULL;
    }
  }

  /// @return > 0 if rehashed, 0 if no rehash was needed, < 0 on error
  int maybe_rehash() {
    if (float(size_ + 1) > float(buckets_.size()) * max_load_factor_) {
      return rehash();
    }
    return 0;
  }

  /// @return > 0 if rehashed, 0 if no rehash was needed, < 0 on error
  int rehash() {
    size_type bucket_count = buckets_.size() << 1;
    if (bucket_count == 0) {
      return -1; // overflow: bucket count is already largest power of 2
    }
    Vector<Node *> buckets;
    if (!buckets.resize(bucket_count)) {
      return -1; // allocation failed
    }
    size_type i;
    for (i = 0; i < buckets_.size(); ++i) {
      Node *node = buckets_[i];
      while (node) {
        Node *next = node->next;
        size_type index = bucket_index(node->key, bucket_count);
        node->next = buckets[index];
        buckets[index] = node;
        node = next;
      }
    }
    buckets_.swap(buckets);
    return 1;
  }

private:
  Vector<Node *> buckets_;
  size_type size_;
  float max_load_factor_;
};

#endif /* TWIN_STL_HASHMAP_H */
