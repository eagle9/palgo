#include <iostream>
#include <atomic>
#include <thread>
#include <vector>
#include <cassert>

using namespace std;

class AtomicCounter {
private:
    atomic<int> counter{0};

public:
    void increment() {
        counter.fetch_add(1);
    }

    void decrement() {
        counter.fetch_sub(1);
    }

    int get() const {
        return counter.load();
    }

    void reset() {
        counter.store(0);
    }
};

// Helper function to run multiple worker threads
void runThreads(AtomicCounter& counter,
                int numThreads,
                int numIterations,
                bool increment) {

    vector<thread> threads;

    for (int i = 0; i < numThreads; i++) {
        threads.emplace_back([&counter, numIterations, increment]() {
            for (int j = 0; j < numIterations; j++) {
                if (increment) {
                    counter.increment();
                } else {
                    counter.decrement();
                }
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }
}

// Test 1: Single thread
void testSingleThread() {
    AtomicCounter counter;

    runThreads(counter, 1, 1000, true);

    assert(counter.get() == 1000);

    cout << "Test 1 passed: "
         << counter.get() << endl;
}

// Test 2: Multiple threads incrementing
void testMultipleThreads() {
    AtomicCounter counter;

    runThreads(counter, 4, 100000, true);

    assert(counter.get() == 400000);

    cout << "Test 2 passed: "
         << counter.get() << endl;
}

// Test 3: Multiple threads decrementing
void testDecrement() {
    AtomicCounter counter;

    runThreads(counter, 4, 100000, false);

    assert(counter.get() == -400000);

    cout << "Test 3 passed: "
         << counter.get() << endl;
}

// Test 4: Concurrent increment and decrement
void testMixedOperations() {
    AtomicCounter counter;
    vector<thread> threads;

    int num_threads = 4;
    int num_iterations = 100000;

    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([&counter, num_iterations]() {
            for (int j = 0; j < num_iterations; j++) {
                counter.increment();
            }
        });

        threads.emplace_back([&counter, num_iterations]() {
            for (int j = 0; j < num_iterations; j++) {
                counter.decrement();
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    assert(counter.get() == 0);

    cout << "Mixed operations test passed!" << endl;
}
// Test 5: Reset counter
void testReset() {
    AtomicCounter counter;

    runThreads(counter, 4, 100000, true);

    assert(counter.get() == 400000);

    counter.reset();

    assert(counter.get() == 0);

    cout << "Test 5 passed: "
         << counter.get() << endl;
}

int main() {
    testSingleThread();
    testMultipleThreads();
    testDecrement();
    testMixedOperations();
    testReset();

    cout << "\nAll tests passed!" << endl;

    return 0;
}
