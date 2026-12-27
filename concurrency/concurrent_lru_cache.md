# 10. Implement a concurrent LRU cache in C++17

Companion to [concurrent_lru_cache.cpp](./concurrent_lru_cache.cpp). Keep both files in the same directory.

## Problem statement

Implement a fixed-capacity cache with integer keys and values. When inserting a new key into a full cache, evict the **least recently used (LRU)** key. A successful lookup, insertion, or update counts as use. A miss leaves the order unchanged.

| Operation | Required behavior |
|---|---|
| `get(key)` | Return the value and promote the key to most recently used, or return `std::nullopt` on a miss. |
| `put(key, value)` | Insert or overwrite the value and promote the key. At capacity zero, do nothing. |
| `peek(key)` | Return the value or `std::nullopt` without changing recency. |
| `size()` | Return the current entry count. |

Multiple threads may call any method. Each call must appear to take effect at a single instant between its invocation and return. Maintain one global recency order. Aim for average O(1) work per operation, excluding lock wait time, and O(capacity) storage.

## Step 1. Work through eviction by hand

Start with capacity two. The leftmost key is the most recently used.

| Call | Result | Keys after call | Why |
|---|---|---|---|
| `put(1, 10)` | — | 1 | First insertion |
| `put(2, 20)` | — | 2, 1 | New key goes first |
| `get(1)` | 10 | 1, 2 | Key 1 moves to the front |
| `put(3, 30)` | — | 3, 1 | Key 2 was last |
| `peek(1)` | 10 | 3, 1 | Observation leaves key 1 last |
| `put(4, 40)` | — | 4, 3 | Key 1 is evicted |

**Check yourself.** If the fifth call were `get(1)`, which key would the sixth call evict? Key 3, because the order would become 1, 3.

## Step 2. Choose a structure for each job

A hash map finds a key quickly but does not track the order of use. A doubly linked list keeps the eviction candidate at the back, but searching it by key takes O(n). Store a list iterator in the map so a lookup leads directly to the node.

```cpp
struct Entry { int key, value; };
using List = std::list<Entry>;

const std::size_t capacity_;
List order_;
std::unordered_map<int, List::iterator> index_;
mutable std::shared_mutex mutex_;
```

Why store the key twice? Eviction starts at the back of the list. Reading that node's key lets us remove the matching map entry without scanning the map.

## Step 3. Define what must stay consistent

Before releasing the lock after each operation, check these invariants mentally.

- Each key appears exactly once in the list and once in the map.
- Each map iterator points to the list node with the matching key.
- Both containers have the same size, at most the configured capacity.
- The front is the most recently used entry and the back is the eviction candidate.

One mutex protects both containers because each update must preserve their relationship.

## Step 4. Implement lookup and promotion

```cpp
std::optional<int> get(int key) {
    std::unique_lock lock(mutex_);
    auto it = index_.find(key);
    if (it == index_.end()) return std::nullopt;

    auto node = it->second;
    order_.splice(order_.begin(), order_, node);
    return node->value;
}
```

Read the two iterators separately. `it` refers to a map entry. Its `second` field holds a list iterator, so `node->value` accesses the cached integer.

Read `splice` as “place this node before the current first node.” Its arguments are the destination position, source list, and node to move. Relinking a single node takes O(1) and preserves its iterator. The map needs no update.

Returning a copy lets the caller keep the value even if another thread immediately evicts the node. The optional result distinguishes a miss from a stored value of `-1`.

## Step 5. Implement insertion, update, and eviction

1. Return immediately if capacity is zero. The capacity is immutable.
2. Acquire exclusive ownership and search the map.
3. For an existing key, overwrite its value, move its node to the front, and return. Updating a full cache evicts nothing.
4. For a new key, push a node to the front and insert its iterator into the map. If map insertion throws, remove the new node and rethrow.
5. If the size exceeds capacity, erase the tail key from the map before destroying its list node.

```cpp
if (order_.size() > capacity_) {
    index_.erase(order_.back().key);
    order_.pop_back();
}
```

Inserting before eviction preserves the old entry if allocation fails. The exclusive lock hides the temporary extra node from other callers.

## Step 6. Choose reader and writer locks

**Does the operation change shared state?** A successful `get` can change which key the next insertion evicts. That makes it a writer even when the integer value stays the same.

| Method | Lock on the same mutex | Can overlap with |
|---|---|---|
| `get`, `put` | `std::unique_lock` | No other lock holder |
| `peek`, `size` | `std::shared_lock` | Other shared readers |

```cpp
std::optional<int> peek(int key) const {
    std::shared_lock lock(mutex_);
    auto it = index_.find(key);
    if (it == index_.end()) return std::nullopt;
    return it->second->value;
}
```

The method is `const` because it leaves the cache contents and order unchanged. The mutex is `mutable` because acquiring it changes its internal synchronization state. Both lock wrappers release ownership automatically on scope exit, including early returns.

### Why hold the lock from lookup through promotion?

Imagine trying to reduce contention by splitting a lookup into two phases.

1. Thread A finds key 1 under a shared lock, saves the list iterator, and unlocks.
2. Thread B inserts key 3 and evicts key 1.
3. Thread A acquires an exclusive lock and calls `splice` with the saved iterator.

The iterator now points to a destroyed node. Using it is undefined behavior. The implementation takes the exclusive lock at the start of `get`, including for misses. If you release a shared lock and reacquire exclusive ownership, repeat the lookup before using the node.

## Step 7. Test behavior and concurrency

Build and run the companion program on macOS from the directory containing both files.

```bash
clang++ -std=c++17 -O2 -Wall -Wextra -pthread concurrent_lru_cache.cpp -o lru
./lru
```

The first four tests cover promotion and eviction, peek ordering, updates with a valid negative value, and zero capacity. The fifth launches eight workers for 10,000 iterations each. A single promise signals a shared future so all workers can start once the gate opens.

The stress test writes `value = key * 10`. Every hit must satisfy that relationship. A miss is legal even immediately after a successful insertion because another thread can evict the key between calls. Each method is atomic from the caller's perspective. A sequence of two calls has no such guarantee.

For an additional race check, run ThreadSanitizer separately.

```bash
clang++ -std=c++17 -O1 -g -fsanitize=thread -pthread concurrent_lru_cache.cpp -o lru_tsan
./lru_tsan
```

A passing stress test or clean sanitizer run covers only the thread schedules exercised. Use the locking argument in Step 6 to explain correctness.

## Step 8. Discuss lock granularity and contention

If 99% of requests are `get` and 1% are `put`, how many take a shared lock in this design? **Zero.** Both methods take the exclusive lock for a positive-capacity cache.

| Design | Benefit | Trade-off |
|---|---|---|
| One ordinary mutex | Simple baseline for exact global LRU | All calls serialize |
| One shared mutex | Concurrent `peek` and `size` calls | Reader-writer coordination adds overhead |
| Independent shards selected by key hash | Different shards can update concurrently | Each shard evicts locally, so global LRU is lost |

Benchmark the first two designs with the same key distribution, hit rate, thread count, and mix of operations. Measure throughput and p99 latency. Consider sharding only if the requirements allow per-shard eviction.
