#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <atomic>
#include <thread>
using namespace std;

template<size_t N>
class SpscQueue {
    static_assert(N > 0);
    static_assert(atomic<size_t>::is_always_lock_free);
    int data[N+1]{}; // One unused slot distinguishes full from empty.
    atomic<size_t> head{0}; // Only the consumer advances head.
    atomic<size_t> tail{0}; // Only the producer advances tail.
public:
    bool push(int value) {
        auto t = tail.load(memory_order_relaxed);
        auto next = (t+1) % (N+1);
        if (next == head.load(memory_order_acquire)) return false;
        data[t] = value;
        tail.store(next,memory_order_release); // Publish completed write.
        return true;
    }
    bool pop(int& value) {
        auto h = head.load(memory_order_relaxed);
        if (h == tail.load(memory_order_acquire)) return false;
        value = data[h];
        head.store((h+1) % (N+1),memory_order_release); // Allow reuse.
        return true;
    }
};

int main() {
    SpscQueue<2> q;
    int x = -1;
    assert(!q.pop(x) && x == -1);
    assert(q.push(1) && q.push(2) && !q.push(3));
    assert(q.pop(x) && x == 1 && q.push(3));
    assert(q.pop(x) && x == 2 && q.pop(x) && x == 3);
    SpscQueue<7> stream;
    thread producer([&] {
        for (int i = 0; i < 100000; ++i)
            while (!stream.push(i)) this_thread::yield();
    });
    for (int i = 0; i < 100000; ++i) {
        while (!stream.pop(x)) this_thread::yield();
        assert(x == i);
    }
    producer.join();
    assert(!stream.pop(x));
    cout << "24_spsc.cpp tests passed" << endl;
}
