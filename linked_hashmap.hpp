/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
    /**
     * In linked_hashmap, iteration ordering is differ from map,
     * which is the order in which keys were inserted into the map.
     * You should maintain a doubly-linked list running through all
     * of its entries to keep the correct iteration order.
     *
     * Note that insertion order is not affected if a key is re-inserted
     * into the map.
     */
    
template<
	class Key,
	class T,
	class Hash = std::hash<Key>, 
	class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
	typedef pair<const Key, T> value_type;

	// Node structure - entry for both hash table and linked list
	struct Node {
		value_type* kv;           // pointer to key-value pair
		Node* hash_next;          // next in hash bucket
		Node* prev;               // prev in insertion order list
		Node* next;               // next in insertion order list
		
		Node() : kv(nullptr), hash_next(nullptr), prev(nullptr), next(nullptr) {}
	};

	class const_iterator;
	class iterator {
	private:
		Node* node;
		const linked_hashmap* map;

	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::bidirectional_iterator_tag;

		friend class const_iterator;
		friend class linked_hashmap;

		iterator() : node(nullptr), map(nullptr) {}
		iterator(Node* n, const linked_hashmap* m) : node(n), map(m) {}
		iterator(const iterator &other) : node(other.node), map(other.map) {}

		iterator operator++(int) {
			if (!node || !node->next) throw invalid_iterator();
			iterator tmp = *this;
			node = node->next;
			return tmp;
		}

		iterator & operator++() {
			if (!node || !node->next) throw invalid_iterator();
			node = node->next;
			return *this;
		}

		iterator operator--(int) {
			if (!node || !node->prev || !node->prev->kv) throw invalid_iterator();
			iterator tmp = *this;
			node = node->prev;
			return tmp;
		}

		iterator & operator--() {
			if (!node || !node->prev || !node->prev->kv) throw invalid_iterator();
			node = node->prev;
			return *this;
		}

		value_type & operator*() const {
			if (!node || !node->kv) throw invalid_iterator();
			return *(node->kv);
		}

		bool operator==(const iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator!=(const iterator &rhs) const {
			return node != rhs.node;
		}

		bool operator!=(const const_iterator &rhs) const {
			return node != rhs.node;
		}

		value_type* operator->() const noexcept {
			return node->kv;
		}

		Node* getNode() const { return node; }
	};
 
	class const_iterator {
	private:
		Node* node;
		const linked_hashmap* map;

	public:
		using difference_type = std::ptrdiff_t;
		using value_type = const typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::bidirectional_iterator_tag;

		friend class iterator;
		friend class linked_hashmap;

		const_iterator() : node(nullptr), map(nullptr) {}
		const_iterator(Node* n, const linked_hashmap* m) : node(n), map(m) {}
		const_iterator(const const_iterator &other) : node(other.node), map(other.map) {}
		const_iterator(const iterator &other) : node(other.node), map(other.map) {}

		const_iterator operator++(int) {
			if (!node || !node->next) throw invalid_iterator();
			const_iterator tmp = *this;
			node = node->next;
			return tmp;
		}

		const_iterator & operator++() {
			if (!node || !node->next) throw invalid_iterator();
			node = node->next;
			return *this;
		}

		const_iterator operator--(int) {
			if (!node || !node->prev || !node->prev->kv) throw invalid_iterator();
			const_iterator tmp = *this;
			node = node->prev;
			return tmp;
		}

		const_iterator & operator--() {
			if (!node || !node->prev || !node->prev->kv) throw invalid_iterator();
			node = node->prev;
			return *this;
		}

		const value_type & operator*() const {
			if (!node || !node->kv) throw invalid_iterator();
			return *(node->kv);
		}

		bool operator==(const const_iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator==(const iterator &rhs) const {
			return node == rhs.node;
		}

		bool operator!=(const const_iterator &rhs) const {
			return node != rhs.node;
		}

		bool operator!=(const iterator &rhs) const {
			return node != rhs.node;
		}

		const value_type* operator->() const noexcept {
			return node->kv;
		}

		Node* getNode() const { return node; }
	};

private:
	Node** buckets;
	Node* head;    // dummy head for list
	Node* tail;    // dummy tail for list
	size_t bucket_count;
	size_t sz;
	Hash hasher;
	Equal equaler;

	static const size_t INITIAL_BUCKET_COUNT = 16;

	size_t getBucket(const Key& key) const {
		return hasher(key) % bucket_count;
	}

	void init() {
		buckets = new Node*[bucket_count];
		for (size_t i = 0; i < bucket_count; i++) {
			buckets[i] = nullptr;
		}
		head = new Node();
		tail = new Node();
		head->next = tail;
		tail->prev = head;
		sz = 0;
	}

	Node* findInBucket(size_t bucket_idx, const Key& key) const {
		Node* curr = buckets[bucket_idx];
		while (curr) {
			if (equaler(curr->kv->first, key)) {
				return curr;
			}
			curr = curr->hash_next;
		}
		return nullptr;
	}

	void addToList(Node* node) {
		node->prev = tail->prev;
		node->next = tail;
		tail->prev->next = node;
		tail->prev = node;
	}

	void removeFromList(Node* node) {
		node->prev->next = node->next;
		node->next->prev = node->prev;
	}

	void removeFromHash(Node* node) {
		size_t bucket_idx = getBucket(node->kv->first);
		Node** curr = &buckets[bucket_idx];
		while (*curr) {
			if (*curr == node) {
				*curr = node->hash_next;
				return;
			}
			curr = &((*curr)->hash_next);
		}
	}

	void deleteAllNodes() {
		Node* curr = head->next;
		while (curr != tail) {
			Node* next = curr->next;
			if (curr->kv) {
				delete curr->kv;
			}
			delete curr;
			curr = next;
		}
		delete head;
		delete tail;
		delete[] buckets;
	}

	void rehash(size_t new_count) {
		if (new_count <= bucket_count) return;

		Node** new_buckets = new Node*[new_count];
		for (size_t i = 0; i < new_count; i++) {
			new_buckets[i] = nullptr;
		}

		// Rehash all existing nodes
		Node* curr = head->next;
		while (curr != tail) {
			curr->hash_next = nullptr;
			size_t idx = hasher(curr->kv->first) % new_count;
			curr->hash_next = new_buckets[idx];
			new_buckets[idx] = curr;
			curr = curr->next;
		}

		delete[] buckets;
		buckets = new_buckets;
		bucket_count = new_count;
	}

public:
	linked_hashmap() : bucket_count(INITIAL_BUCKET_COUNT), sz(0) {
		init();
	}

	linked_hashmap(const linked_hashmap &other) : bucket_count(other.bucket_count), sz(0) {
		init();
		for (Node* curr = other.head->next; curr != other.tail; curr = curr->next) {
			insert(*(curr->kv));
		}
	}

	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this != &other) {
			// Clear current content
			Node* curr = head->next;
			while (curr != tail) {
				Node* next = curr->next;
				if (curr->kv) {
					delete curr->kv;
				}
				delete curr;
				curr = next;
			}

			// Reset buckets
			for (size_t i = 0; i < bucket_count; i++) {
				buckets[i] = nullptr;
			}
			head->next = tail;
			tail->prev = head;
			sz = 0;

			// Copy from other
			for (Node* curr = other.head->next; curr != other.tail; curr = curr->next) {
				insert(*(curr->kv));
			}
		}
		return *this;
	}

	~linked_hashmap() {
		deleteAllNodes();
	}

	T & at(const Key &key) {
		size_t bucket_idx = getBucket(key);
		Node* node = findInBucket(bucket_idx, key);
		if (!node) throw index_out_of_bound();
		return node->kv->second;
	}

	const T & at(const Key &key) const {
		size_t bucket_idx = getBucket(key);
		Node* node = findInBucket(bucket_idx, key);
		if (!node) throw index_out_of_bound();
		return node->kv->second;
	}

	T & operator[](const Key &key) {
		size_t bucket_idx = getBucket(key);
		Node* node = findInBucket(bucket_idx, key);
		if (!node) {
			// Insert with default value
			auto result = insert(value_type(key, T()));
			return result.first->second;
		}
		return node->kv->second;
	}

	const T & operator[](const Key &key) const {
		return at(key);
	}

	iterator begin() {
		return iterator(head->next, this);
	}

	const_iterator cbegin() const {
		return const_iterator(head->next, this);
	}

	iterator end() {
		return iterator(tail, this);
	}

	const_iterator cend() const {
		return const_iterator(tail, this);
	}

	bool empty() const {
		return sz == 0;
	}

	size_t size() const {
		return sz;
	}

	void clear() {
		Node* curr = head->next;
		while (curr != tail) {
			Node* next = curr->next;
			if (curr->kv) {
				delete curr->kv;
			}
			delete curr;
			curr = next;
		}
		for (size_t i = 0; i < bucket_count; i++) {
			buckets[i] = nullptr;
		}
		head->next = tail;
		tail->prev = head;
		sz = 0;
	}

	pair<iterator, bool> insert(const value_type &value) {
		size_t bucket_idx = getBucket(value.first);
		Node* existing = findInBucket(bucket_idx, value.first);
		if (existing) {
			return pair<iterator, bool>(iterator(existing, this), false);
		}

		if (sz >= bucket_count) {
			rehash(bucket_count * 2);
			bucket_idx = getBucket(value.first);
		}

		Node* newNode = new Node();
		newNode->kv = new value_type(value);

		// Add to hash bucket
		newNode->hash_next = buckets[bucket_idx];
		buckets[bucket_idx] = newNode;

		// Add to list
		addToList(newNode);
		sz++;

		return pair<iterator, bool>(iterator(newNode, this), true);
	}

	void erase(iterator pos) {
		if (pos.map != this || pos == end() || !pos.getNode() || !pos.getNode()->kv) {
			throw invalid_iterator();
		}
		
		Node* node = pos.getNode();
		removeFromList(node);
		removeFromHash(node);
		
		if (node->kv) {
			delete node->kv;
		}
		delete node;
		sz--;
	}

	size_t count(const Key &key) const {
		size_t bucket_idx = getBucket(key);
		return findInBucket(bucket_idx, key) ? 1 : 0;
	}

	iterator find(const Key &key) {
		size_t bucket_idx = getBucket(key);
		Node* node = findInBucket(bucket_idx, key);
		if (!node) return end();
		return iterator(node, this);
	}

	const_iterator find(const Key &key) const {
		size_t bucket_idx = getBucket(key);
		Node* node = findInBucket(bucket_idx, key);
		if (!node) return cend();
		return const_iterator(node, this);
	}
};

}

#endif
