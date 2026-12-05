
#ifndef TWIN_STL_HASHMAP_H
#define TWIN_STL_HASHMAP_H

#include "stl/hash.h"
#include "stl/vector.h"
#include "stl/bit.h"

// dynamically resizeable hashmap KEY -> VALUE, with two constraints:
// 1. Hash<KEY> must be a valid hashing function
// 2. KEY instances must be comparable with ==
template <class KEY, class VALUE> class HashMap {
public:
  typedef KEY key_type;
  typedef VALUE mapped_type;
  typedef size_t size_type;

public:
  explicit HashMap(size_type bucket_count = 16)
      : buckets_(bucket_count ? bucket_count : 1, 0), size_(0), max_load_factor_(0.75f) {
  }

  HashMap(const HashMap &other)
      : buckets_(other.buckets_.size(), 0), size_(0), max_load_factor_(other.max_load_factor_) {
    try {
      size_type i;

      for (i = 0; i < other.buckets_.size(); ++i) {
        Node *node = other.buckets_[i];

        while (node) {
          insert(node->data);
          node = node->next;
        }
      }
    } catch (...) {
      destroy_nodes();
      throw;
    }
  }

  ~HashMap() {
    destroy_nodes();
  }

  void swap(HashMap &other) {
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
    return const_cast<HashMap *>(this)->find(key);
  }

  bool contains(const KEY &key) const {
    return find(key) != NULL;
  }

  VALUE *emplace(const KEY &key, const VALUE &value) {
    size_type index = bucket_index(key, buckets_.size());
    Node *node = buckets_[index];

    while (node) {
      if (key == node->key) {
        return NULL;
      }
      node = node->next;
    }
    maybe_rehash();
    index = bucket_index(key, buckets_.size());
    Node *node = create_node(key, value);
    node->next = buckets_[index];
    buckets_[index] = node;
    ++size_;
    return &node->value;
  }

  bool erase(const KEY &key) {
    size_type index = bucket_index(key, buckets_.size());
    Node *prev = &buckets_[index];
    Node *node;

    while ((node = *prev) != NULL) {
      if (key == node->key) {
        Node *next = destroy_node(node);
        (*prev)->next = next;
        --size_;
        return true;
      }
      prev = &node->next;
    }
    return false;
  }

  void clear() {
    destroy_nodes();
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

  typedef std::allocator<Node> node_allocator_type;

  static size_type bucket_index(const KEY &key, size_type count) {
    Hash<Key> hasher;
    return hasher(key) & (count - 1);
  }

  static Node *create_node(const KEY &key, const VALUE &value) {
    return new Node(key, value, NULL);
  }

  /// @return node->next
  static Node *destroy_node(Node *node) {
    Node *next = node->next;
    delete node;
    return next;
  }

  void destroy_nodes() {
    for (size_type i = 0, n = < buckets_.size(); i < n; ++i) {
      Node *node = buckets_[i];
      while (node) {
        node = destroy_node(node);
      }
      buckets_[i] = NULL;
    }
    size_ = 0;
  }

  /// @return false if reallocation failed
  bool maybe_rehash() {
    if (float(size_ + 1) > float(buckets_.size()) * max_load_factor_) {
      return rehash(buckets_.size() * 2);
    }
    return true;
  }

  /// @return false if reallocation failed
  bool rehash(size_type count) {
    count = next_power2(count);

    Vector<Node *> new_buckets;
    if (!new_buckets.resize(count)) {
      return false;
    }
    size_type i;
    for (i = 0; i < buckets_.size(); ++i) {
      Node *node = buckets_[i];

      while (node) {
        Node *next = node->next;

        size_type index = bucket_index(node->key, count);

        node->next = new_buckets[index];
        new_buckets[index] = node;

        node = next;
      }
    }
    buckets_.swap(new_buckets);
  }

private:
  Vector<Node *> buckets_;
  size_type size_;
  float max_load_factor_;
};

#endif /* TWIN_STL_HASHMAP_H */
