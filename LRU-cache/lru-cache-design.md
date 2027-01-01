# LRU cache design in C++17

**Interview summary.** A hash map tells me where a key lives. A doubly linked list tells me which key to evict. Every successful access moves one entry to the front, so the back always holds the least recently used entry.

## 1. Contract and decision order

Capacity counts entries. Keys and values are integers. This exercise reserves `-1` for a miss. Use `std::optional<int>` if every integer must be a valid value.

| Operation | Action | Size change |
|---|---|---|
| Get a missing key | Return −1 and leave the order unchanged | 0 |
| Get an existing key | Promote the node and return its value | 0 |
| Put an existing key | Update the value, promote the node and return | 0 |
| Put a new key with space available | Insert at the front and index it | +1 |
| Put a new key into a full cache | Evict the back, then insert at the front | 0 |
| Put at zero capacity | Return immediately | 0 |

**Check for an existing key before evicting.** Only a new key needs space. This is the main reason `put()` has more branches than `get()`.

## 2. Trace a full cache

Capacity is three. Each row shows the entries after the operation, from most recently used (MRU) to least recently used (LRU).

| Operation | Front → back | Result |
|---|---|---|
| Insert keys 1, 2, 3 in order | (3,30) → (2,20) → (1,10) | Full |
| `get(1)` | (1,10) → (3,30) → (2,20) | Returns 10 |
| `put(3,300)` | (3,300) → (1,10) → (2,20) | Updates 3 without evicting |
| `put(4,40)` | (4,40) → (3,300) → (1,10) | Evicts 2 |
| `get(2)` | (4,40) → (3,300) → (1,10) | Returns −1 |

Key 1 survives even though it was inserted first. Reading it changed the eviction order.

## 3. What each container stores

`cache_` owns the entries. Each node holds a key and a value. The hash map `index_` stores a key and an iterator pointing directly to that node.

After the trace, suppose `auto it = index_.find(3);` succeeds.

| Expression | What it gives you |
|---|---|
| `it->first` | Map key 3 |
| `it->second` | Iterator to the list node holding (3,300) |
| `it->second->first` | Key 3 stored in the node |
| `it->second->second` | Cached value 300 |

**Why store the key twice?** Lookup starts at the map and goes to the list. Eviction goes in the opposite direction. The key in `cache_.back().first` lets us erase the map entry without scanning the map.

After each completed operation, both containers must have the same size, at most the capacity. Each key occurs once in the list, and its map iterator points to that exact node.

## 4. How splice works

Read `cache_.splice(cache_.begin(), cache_, node)` as “take this node from this list and reconnect it just before the first element.”

| Argument | Meaning |
|---|---|
| `cache_.begin()` | Destination position. Insert before this iterator. |
| `cache_` | Source list. Here it is also the destination. |
| `node` | Iterator selecting the one entry to move. |

The single-node operation changes links in constant time. The entry stays at the same address, so the iterator in the map remains valid. If the node is already first, the operation has no effect. Erasing and reinserting would invalidate the old iterator and require a map update.

## 5. Implementation

Save the following two C++ blocks together as `lru_cache.cpp`. The helper gives both access paths the same promotion logic.

```cpp
#include <cassert>
#include <cstddef>
#include <iostream>
#include <list>
#include <unordered_map>
#include <utility>

class LRUCache {
    using Entry = std::pair<int, int>;
    using Cache = std::list<Entry>;
    using Iterator = Cache::iterator;

    const std::size_t capacity_;
    Cache cache_;                             // Front = MRU, back = LRU
    std::unordered_map<int, Iterator> index_; // Key -> list node

    void promote(Iterator node) {
        cache_.splice(cache_.begin(), cache_, node);
    }

public:
    explicit LRUCache(std::size_t capacity) : capacity_(capacity) {}

    // A shallow copy of the index would point into the original list.
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    int get(int key) {
        auto it = index_.find(key);
        if (it == index_.end()) return -1;

        auto node = it->second;
        promote(node);
        return node->second;
    }

    void put(int key, int value) {
        if (capacity_ == 0) return;

        // 1. Update and promote. No additional space needed.
        auto it = index_.find(key);
        if (it != index_.end()) {
            auto node = it->second;
            node->second = value;
            promote(node);
            return;
        }

        // 2. Only a new key can require eviction.
        if (cache_.size() == capacity_) {
            index_.erase(cache_.back().first);
            cache_.pop_back();
        }

        // 3. Insert the entry and record its location.
        cache_.emplace_front(key, value);
        try {
            index_.emplace(key, cache_.begin());
        } catch (...) {
            cache_.pop_front();  // Undo an unindexed insertion.
            throw;
        }
    }
};
```

The rollback keeps the containers consistent if map insertion throws. An entry already evicted remains evicted. The implementation therefore provides a basic exception guarantee.

## 6. Eight regression tests

Keep assertions enabled. A successful `get()` changes the order, so even a test assertion can affect which key gets evicted next.

```cpp
int main() {
    {   // 1. Hit and miss
        LRUCache c(3);
        c.put(1, 10);
        assert(c.get(1) == 10);
        assert(c.get(9) == -1);
    }
    {   // 2. Evict the oldest untouched entry
        LRUCache c(2);
        c.put(1, 10); c.put(2, 20); c.put(3, 30);
        assert(c.get(1) == -1);
        assert(c.get(2) == 20 && c.get(3) == 30);
    }
    {   // 3. A read changes the next victim
        LRUCache c(2);
        c.put(1, 10); c.put(2, 20);
        int result = c.get(1);
        assert(result == 10);
        c.put(3, 30);
        assert(c.get(2) == -1 && c.get(1) == 10);
    }
    {   // 4. An update alone must promote the key
        LRUCache c(2);
        c.put(1, 10); c.put(2, 20);
        c.put(1, 100);
        // Reading 1 here would mask a missing promotion in put().
        c.put(3, 30);
        assert(c.get(2) == -1 && c.get(1) == 100);
        assert(c.get(3) == 30);
    }
    {   // 5. Capacity one
        LRUCache c(1);
        c.put(1, 10); c.put(2, 20);
        assert(c.get(1) == -1 && c.get(2) == 20);
    }
    {   // 6. Capacity zero
        LRUCache c(0);
        c.put(1, 10);
        assert(c.get(1) == -1);
    }
    {   // 7. Repeated promotion of the front node
        LRUCache c(2);
        c.put(1, 10); c.put(2, 20);
        for (int i = 0; i < 1000; ++i) {
            int result = c.get(1);
            assert(result == 10);
        }
        c.put(3, 30);
        assert(c.get(2) == -1 && c.get(1) == 10);
    }
    {   // 8. Continuous eviction
        LRUCache c(3);
        for (int i = 1; i <= 10000; ++i) c.put(i, i * 10);
        for (int i = 1; i <= 9997; ++i) assert(c.get(i) == -1);
        for (int i = 9998; i <= 10000; ++i) assert(c.get(i) == i * 10);
    }
    std::cout << "All 8 tests passed!\n";
}
```

Compile and run on macOS with assertions enabled.

```bash
clang++ -std=c++17 -Wall -Wextra -pedantic lru_cache.cpp -o lru_cache
./lru_cache
```

## 7. Cost and concurrency

For **n** cached entries, storage is O(n). Both operations take O(1) on average and O(n) in the worst case because of the hash table. Moving a known list node takes O(1) even in the worst case.

The implementation above is single-threaded. For a thread-safe first version, include `<mutex>`, add one `std::mutex mutex_;` member, and put `std::lock_guard<std::mutex> lock(mutex_);` at the start of both public operations. Keep the lock through lookup, promotion, eviction and value copying. The private helper runs under the caller’s lock.

Two reads of different keys can both change the same front links. A shared lock around `get()` therefore allows a data race. Releasing the lock after lookup also lets another thread evict the selected node before promotion.

If contention becomes measurable, consider a separate read-only `peek()` that leaves recency unchanged, or partition keys across independently locked caches. Sharding gives exact LRU within each shard and loses global eviction order. The eight tests above check sequential behavior only.
