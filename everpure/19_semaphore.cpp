#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <chrono>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <atomic>
#include <condition_variable>
#include <future>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>
using namespace std;

class Semaphore {
    mutex m;
    condition_variable ready;
    const unsigned limit;
    unsigned permits;
public:
    Semaphore(unsigned capacity, unsigned initial)
        : limit(capacity), permits(initial) {
        if (!limit || initial > limit) throw invalid_argument("permit count");
    }
    void acquire() {
        unique_lock<mutex> lock(m);
        // wait releases m while asleep and reacquires it before checking.
        ready.wait(lock, [this] { return permits > 0; });
        --permits;
    }
    bool tryAcquire() {
        lock_guard<mutex> lock(m);
        if (!permits) return false;
        --permits;
        return true;
    }
    bool release() {
        {
            lock_guard<mutex> lock(m);
            if (permits == limit) return false;
            ++permits;
        }
        ready.notify_one();
        return true;
    }
};

int main() {
    Semaphore gate(1,0);
    assert(!gate.tryAcquire());
    auto waiter = async(launch::async, [&] { gate.acquire(); });
    assert(waiter.wait_for(chrono::milliseconds(10)) == future_status::timeout);
    assert(gate.release());
    waiter.get();
    assert(gate.release() && !gate.release());
    assert(gate.tryAcquire());

    Semaphore pool(3,3);
    atomic<int> active{0}, done{0};
    vector<thread> workers;
    for (int i = 0; i < 8; ++i)
        workers.emplace_back([&] {
            for (int j = 0; j < 500; ++j) {
                pool.acquire();
                assert(++active <= 3);
                this_thread::yield();
                --active;
                ++done;
                assert(pool.release());
            }
        });
    for (auto& t : workers) t.join();
    assert(done == 4000 && active == 0);
    cout << "19_semaphore.cpp tests passed" << endl;
}
