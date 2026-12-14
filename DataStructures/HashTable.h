#pragma once
// ============================================================================
//  HashTable.h  -  Manually implemented hash table with SEPARATE CHAINING
//
//  Implementation : dynamically allocated array of bucket pointers; every
//                   bucket is a manually linked chain of Entry nodes.
//  Keys           : int     Values: generic V
//  Hash function  : h(k) = ((k mod capacity) + capacity) mod capacity
//                   (the extra step keeps negative keys in range)
//  Complexity     : insert / search / remove  O(1) average, O(n) worst case
//  Used by        : PuzzleManager (puzzles by ID), GameManager (rooms by ID),
//                   Visualizer (Hash Table tab)
// ============================================================================

#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace ds {

template <typename V>
class HashTable {
public:
    explicit HashTable(std::size_t capacity = 11) : cap(capacity == 0 ? 1 : capacity) {
        buckets = new Entry*[cap];
        for (std::size_t i = 0; i < cap; ++i) {
            buckets[i] = nullptr;
        }
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Hash function based on modulo capacity.
    std::size_t hash(int key) const noexcept {
        const long long c = static_cast<long long>(cap);
        return static_cast<std::size_t>(((static_cast<long long>(key) % c) + c) % c);
    }

    // Inserts a new key, or updates the value if the key already exists.
    // Returns true if a NEW entry was created.
    bool insert(int key, V value) {
        Entry* existing = findEntry(key);
        if (existing != nullptr) {
            existing->value = std::move(value);
            return false;
        }
        const std::size_t index = hash(key);
        // New entries go to the front of the chain: O(1).
        buckets[index] = new Entry(key, std::move(value), buckets[index]);
        ++count;
        return true;
    }

    // Returns a pointer to the stored value or nullptr when the key is missing.
    V* search(int key) {
        Entry* e = findEntry(key);
        return e ? &e->value : nullptr;
    }
    const V* search(int key) const {
        const Entry* e = findEntry(key);
        return e ? &e->value : nullptr;
    }

    bool contains(int key) const { return findEntry(key) != nullptr; }

    // Removes the key from its chain (head / middle / tail of the chain).
    bool remove(int key) {
        const std::size_t index = hash(key);
        Entry* prev = nullptr;
        Entry* cur = buckets[index];
        while (cur != nullptr && cur->key != key) {
            prev = cur;
            cur = cur->next;
        }
        if (cur == nullptr) {
            return false;
        }
        if (prev == nullptr) {
            buckets[index] = cur->next;
        } else {
            prev->next = cur->next;
        }
        delete cur;
        --count;
        return true;
    }

    // Prints every bucket and its chain. Requires operator<< for V.
    void display(std::ostream& out) const {
        for (std::size_t i = 0; i < cap; ++i) {
            out << "[" << i << "]";
            for (const Entry* e = buckets[i]; e != nullptr; e = e->next) {
                out << " -> (" << e->key << ": " << e->value << ")";
            }
            out << " -> NULL\n";
        }
    }

    void clear() noexcept {
        for (std::size_t i = 0; i < cap; ++i) {
            Entry* e = buckets[i];
            while (e != nullptr) {
                Entry* next = e->next;
                delete e;
                e = next;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    bool isEmpty() const noexcept { return count == 0; }
    std::size_t size() const noexcept { return count; }
    std::size_t capacity() const noexcept { return cap; }
    double loadFactor() const noexcept { return static_cast<double>(count) / static_cast<double>(cap); }

    std::size_t bucketLength(std::size_t index) const {
        if (index >= cap) throw std::out_of_range("HashTable::bucketLength index");
        std::size_t n = 0;
        for (const Entry* e = buckets[index]; e != nullptr; e = e->next) ++n;
        return n;
    }

    // Visit every (key, value) of one bucket, in chain order.
    template <typename Func>
    void forEachInBucket(std::size_t index, Func visit) const {
        if (index >= cap) return;
        for (const Entry* e = buckets[index]; e != nullptr; e = e->next) {
            visit(e->key, e->value);
        }
    }

    // Visit every (key, value) in the table, bucket by bucket.
    template <typename Func>
    void forEach(Func visit) const {
        for (std::size_t i = 0; i < cap; ++i) {
            forEachInBucket(i, visit);
        }
    }
    template <typename Func>
    void forEachMutable(Func visit) {
        for (std::size_t i = 0; i < cap; ++i) {
            for (Entry* e = buckets[i]; e != nullptr; e = e->next) {
                visit(e->key, e->value);
            }
        }
    }

private:
    struct Entry {
        int key;
        V value;
        Entry* next;
        Entry(int k, V v, Entry* n) : key(k), value(std::move(v)), next(n) {}
    };

    Entry* findEntry(int key) const {
        for (Entry* e = buckets[hash(key)]; e != nullptr; e = e->next) {
            if (e->key == key) {
                return e;
            }
        }
        return nullptr;
    }

    std::size_t cap;
    Entry** buckets = nullptr;
    std::size_t count = 0;
};

} // namespace ds
