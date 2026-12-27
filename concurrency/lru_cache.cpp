// clang++ -std=c++17 -O2 -Wall -Wextra -pthread lru_cache.cpp -o lru && ./lru
#include <cassert>
#include <cstddef>
#include <future>
#include <iostream>
#include <list>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <thread>
#include <unordered_map>
#include <vector>

class ConcurrentLRUCache {
    struct Entry { int key, value; };
    using List = std::list<Entry>;

    const std::size_t capacity_;
    List order_; // Front is most recently used. Back is the next eviction.
    std::unordered_map<int, List::iterator> index_; // Key -> stable list node
    mutable std::shared_mutex mutex_; // Protects BOTH containers, even in const methods.

public:
    explicit ConcurrentLRUCache(std::size_t capacity) : capacity_(capacity) {}

    std::optional<int> get(int key) {
        std::unique_lock lock(mutex_); // A hit changes recency.
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;

        auto node = it->second;
        // Relink one node in O(1). Its iterator remains valid.
        order_.splice(order_.begin(), order_, node);
        return node->value; // Copy before unlocking, safe after eviction.
    }

    std::optional<int> peek(int key) const {
        std::shared_lock lock(mutex_); // Multiple observers may run together.
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        return it->second->value;
    }

    std::size_t size() const {
        std::shared_lock lock(mutex_);
        return index_.size();
    }

    void put(int key, int value) {
        if (capacity_ == 0) return; // Immutable capacity needs no lock.
        std::unique_lock lock(mutex_);
        auto it = index_.find(key);
        if (it != index_.end()) {
            auto node = it->second;
            node->value = value;
            order_.splice(order_.begin(), order_, node);
            return;
        }

        order_.push_front({key, value});
        try {
            index_.emplace(key, order_.begin());
        } catch (...) {
            order_.pop_front(); // Roll back if map allocation fails.
            throw;
        }

        // No other thread can observe the temporary extra entry.
        if (order_.size() > capacity_) {
            index_.erase(order_.back().key);
            order_.pop_back();
        }
    }
};

int main() {
    ConcurrentLRUCache cache(2);
    cache.put(1, 10);
    cache.put(2, 20);
    assert(cache.get(1) == 10); // Order becomes [1, 2].
    cache.put(3, 30);
    assert(!cache.get(2) && cache.peek(1) == 10);
    std::cout << "PASS: get promotes and eviction removes LRU\n";

    cache.put(4, 40); // peek(1) left order [3, 1].
    assert(!cache.peek(1) && cache.peek(3) == 30);
    std::cout << "PASS: peek preserves order\n";

    cache.put(3, -1);
    cache.put(5, 50);
    assert(cache.size() == 2 && cache.get(3) == -1 && !cache.peek(4));
    std::cout << "PASS: update promotes and -1 is a valid value\n";

    ConcurrentLRUCache disabled(0);
    disabled.put(1, 10);
    assert(disabled.size() == 0 && !disabled.get(1));
    std::cout << "PASS: zero capacity\n";

    ConcurrentLRUCache shared(32);
    std::promise<void> start;
    auto gate = start.get_future().share(); // One signal releases all workers.
    std::vector<std::thread> workers;
    for (int id = 0; id < 8; ++id) {
        workers.emplace_back([&shared, gate, id] {
            gate.wait();
            for (int i = 0; i < 10000; ++i) {
                int key = (i + id * 17) % 64;
                if (id < 4) shared.put(key, key * 10);
                // Another worker may evict the key between calls.
                auto result = id % 2 ? shared.peek(key) : shared.get(key);
                assert(!result || *result == key * 10);
                assert(shared.size() <= 32);
            }
        });
    }
    start.set_value();
    for (auto& worker : workers) worker.join();
    int present = 0;
    for (int key = 0; key < 64; ++key)
        if (shared.peek(key)) ++present;
    assert(present == 32 && shared.size() == 32);
    std::cout << "PASS: 8 threads, 80000 mixed iterations\n";
}
