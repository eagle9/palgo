#include <iostream>
#include <atomic>
#include <thread>
#include <vector>
#include <mutex>
#include <cassert>

using namespace std;

class SpinLock {
private:
    atomic_flag flag = ATOMIC_FLAG_INIT;

public:
    void lock() {
        while (flag.test_and_set(memory_order_acquire)) {
            // Busy waiting
        }
    }

    void unlock() {
        flag.clear(memory_order_release);
    }

    bool try_lock() {
        return !flag.test_and_set(memory_order_acquire);
    }
};

// Test 1: Basic lock and unlock
void testBasic() {
    SpinLock lock;

    lock.lock();
    lock.unlock();

    assert(lock.try_lock());
    lock.unlock();

    cout << "Test 1 passed: Basic lock/unlock" << endl;
}

// Test 2: try_lock on an already held lock
void testTryLock() {
    SpinLock lock;

    lock.lock();

    bool acquired = true;

    thread t([&]() {
        acquired = lock.try_lock();

        if (acquired) {
            lock.unlock();
        }
    });

    t.join();

    assert(!acquired);

    lock.unlock();

    cout << "Test 2 passed: try_lock" << endl;
}

// Test 3: Multiple threads increment a shared counter
void testCounter() {
    SpinLock lock;
    int counter = 0;

    const int numThreads = 8;
    const int iterations = 100000;

    vector<thread> threads;

    for (int i = 0; i < numThreads; i++) {
        threads.emplace_back([&]() {
            for (int j = 0; j < iterations; j++) {
                lock.lock();
                counter++;
                lock.unlock();
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    assert(counter == numThreads * iterations);

    cout << "Test 3 passed: Shared counter = "
         << counter << endl;
}

// Test 4: Use SpinLock with lock_guard (RAII)
void testRAII() {
    SpinLock lock;
    int counter = 0;

    vector<thread> threads;

    for (int i = 0; i < 4; i++) {
        threads.emplace_back([&]() {
            for (int j = 0; j < 10000; j++) {
                lock_guard<SpinLock> guard(lock);
                counter++;
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    assert(counter == 40000);

    cout << "Test 4 passed: RAII counter = "
         << counter << endl;
}

// Test 5: Verify mutual exclusion
void testMutualExclusion() {
    SpinLock lock;

    atomic<int> inside{0};
    vector<thread> threads;

    for (int i = 0; i < 8; i++) {
        threads.emplace_back([&]() {
            for (int j = 0; j < 10000; j++) {
                lock_guard<SpinLock> guard(lock);

                int previous = inside.fetch_add(1);
                assert(previous == 0);

                inside.fetch_sub(1);
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    assert(inside.load() == 0);

    cout << "Test 5 passed: Mutual exclusion" << endl;
}

int main() {
    testBasic();
    testTryLock();
    testCounter();
    testRAII();
    testMutualExclusion();

    cout << "\nAll tests passed!" << endl;

    return 0;
}
