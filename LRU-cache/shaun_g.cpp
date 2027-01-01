#include <cstddef>
#include <list>
#include <unordered_map>
#include <utility>
#include <mutex>
#include <thread>

class LRUCache {
private:
    using Entry = std::pair<int, int>;
    using Cache = std::list<Entry>;
    using Iterator = Cache::iterator;

    const std::size_t capacity_;

    Cache cache_;

    std::unordered_map<int, Iterator> index_;
    std::mutex mtx_;

public:
    explicit LRUCache(std::size_t capacity)
        : capacity_(capacity) {}

    int get(int key) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = index_.find(key);

        if (it == index_.end()) { // not found ,return -1
            return -1;
        }

        // found the key in the index_, Mark as most recently used. recall it of cache entry, key value pair
        // it->first is key,  it->second is Iterator of cache_
        auto node = it->second;
        cache_.splice(cache_.begin(), cache_, node);
        
        //cache_ iter points to key value pair, return value take node->second;
        return node->second;
    }

    void put(int key, int value) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (capacity_ == 0) {
            return;
        }

        auto it = index_.find(key);

        // Case 1: Existing key.
        if (it != index_.end()) {
            auto node = it->second;

            node->second = value;

            cache_.splice(cache_.begin(), cache_, node);
            return;
        }
        
        //new key now

        // Case 2: Cache is full.
        if (cache_.size() == capacity_) {
            int oldestKey = cache_.back().first;

            index_.erase(oldestKey); //erase oldest from index
            cache_.pop_back();  //oldest key at the back, pop it
        }

        // Case 3: Insert a new entry.
        cache_.emplace_front(key, value); //cache unit is pair<int,int>

        index_[key] = cache_.begin(); //add new key to index_
    }
};
#include <cassert>
#include <iostream>

int main() {

    // Test 1: Basic insertion and retrieval
    {
        LRUCache cache(3);

        cache.put(1, 10);
        cache.put(2, 20);
        cache.put(3, 30);

        assert(cache.get(1) == 10);
        assert(cache.get(2) == 20);
        assert(cache.get(3) == 30);
        assert(cache.get(4) == -1);

        std::cout << "Test 1 PASSED: Basic insertion and retrieval\n";
    }

    // Test 2: Evict the least recently used entry
    {
        LRUCache cache(3);

        cache.put(1, 10);
        cache.put(2, 20);
        cache.put(3, 30);

        // MRU -> LRU: [3, 2, 1]

        cache.put(4, 40);

        // Evict 1
        // MRU -> LRU: [4, 3, 2]

        assert(cache.get(1) == -1);
        assert(cache.get(2) == 20);
        assert(cache.get(3) == 30);
        assert(cache.get(4) == 40);

        std::cout << "Test 2 PASSED: LRU eviction\n";
    }

    // Test 3: get() changes recency
    {
        LRUCache cache(3);

        cache.put(1, 10);
        cache.put(2, 20);
        cache.put(3, 30);

        // MRU -> LRU: [3, 2, 1]

        assert(cache.get(1) == 10);

        // MRU -> LRU: [1, 3, 2]

        cache.put(4, 40);

        // Evict 2 instead of 1
        // MRU -> LRU: [4, 1, 3]

        assert(cache.get(2) == -1);
        assert(cache.get(1) == 10);
        assert(cache.get(3) == 30);
        assert(cache.get(4) == 40);

        std::cout << "Test 3 PASSED: Access updates recency\n";
    }

    // Test 4: Update an existing key
    {
        LRUCache cache(2);

        cache.put(1, 10);
        cache.put(2, 20);

        // MRU -> LRU: [2, 1]

        cache.put(1, 100);

        // Update value and move key 1 to front
        // MRU -> LRU: [1, 2]

        cache.put(3, 30);

        // Evict 2
        // MRU -> LRU: [3, 1]

        assert(cache.get(1) == 100);
        assert(cache.get(2) == -1);
        assert(cache.get(3) == 30);

        std::cout << "Test 4 PASSED: Update existing key\n";
    }

    // Test 5: Capacity of one
    {
        LRUCache cache(1);

        cache.put(1, 10);
        assert(cache.get(1) == 10);

        cache.put(2, 20);
        assert(cache.get(1) == -1);
        assert(cache.get(2) == 20);

        cache.put(2, 200);
        assert(cache.get(2) == 200);

        std::cout << "Test 5 PASSED: Capacity of one\n";
    }

    // Test 6: Zero capacity
    {
        LRUCache cache(0);

        cache.put(1, 10);
        cache.put(2, 20);

        assert(cache.get(1) == -1);
        assert(cache.get(2) == -1);

        std::cout << "Test 6 PASSED: Zero capacity\n";
    }

    // Test 7: Repeated access to the same key
    {
        LRUCache cache(2);

        cache.put(1, 10);
        cache.put(2, 20);

        for (int i = 0; i < 1000; ++i) {
            assert(cache.get(1) == 10);
        }

        cache.put(3, 30);

        assert(cache.get(1) == 10);
        assert(cache.get(2) == -1);
        assert(cache.get(3) == 30);

        std::cout << "Test 7 PASSED: Repeated access\n";
    }

    // Test 8: Continuous eviction
    {
        LRUCache cache(3);

        for (int i = 1; i <= 10000; ++i) {
            cache.put(i, i * 10);
        }

        // Only the last three entries should remain.
        // MRU -> LRU: [10000, 9999, 9998]

        for (int i = 1; i <= 9997; ++i) {
            assert(cache.get(i) == -1);
        }

        assert(cache.get(9998) == 99980);
        assert(cache.get(9999) == 99990);
        assert(cache.get(10000) == 100000);

        std::cout << "Test 8 PASSED: Continuous eviction\n";
    }


    // Test 9: Concurrent reads and writes
    {
    const int numThreads = 8;
    const int numOperations = 10000;

    LRUCache cache(100);

    std::vector<std::thread> threads;

    // Create 8 worker threads
    for (int i = 0; i < numThreads; ++i) {

        threads.emplace_back([&cache, i]() {

            for (int j = 0; j < numOperations; ++j) {

                // Each thread owns a unique key
                int key = i;

                // Write
                cache.put(key, j);

                // Read
                int value = cache.get(key);

                // Verify correctness
                assert(value == j);
            }
        });
    }

    // Wait for all threads to finish
    for (auto& t : threads) {
        t.join();
    }

    // Verify final values
    for (int i = 0; i < numThreads; ++i) {
        assert(cache.get(i) == numOperations - 1);
    }

    std::cout << "Test 9 PASSED: Concurrent reads and writes\n";
    }



    std::cout << "\nAll tests passed!\n";

    return 0;
}
