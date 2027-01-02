#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

class Scheduler {
    struct Job {
        Clock::time_point due;
        size_t sequence;
        shared_ptr<packaged_task<void()>> task;
        bool operator<(const Job& other) const {
            // Reverse priority_queue's usual largest-first ordering.
            return due == other.due ? sequence > other.sequence : due > other.due;
        }
    };
    mutex m;
    condition_variable changed;
    priority_queue<Job> jobs;
    size_t sequence = 0;
    bool closing = false;
    thread worker; // Initialize all shared state before starting this thread.

    void run() {
        unique_lock<mutex> lock(m);
        for (;;) {
            if (jobs.empty()) {
                if (closing) return;
                changed.wait(lock);
                continue;
            }
            auto due = jobs.top().due; // Copy before unlocking the heap.
            if (Clock::now() < due) {
                changed.wait_until(lock,due);
                continue; // A newly inserted job may be due earlier.
            }
            auto task = jobs.top().task;
            jobs.pop();
            lock.unlock();
            (*task)(); // packaged_task forwards exceptions to the future.
            task.reset();
            lock.lock();
        }
    }
public:
    Scheduler() : worker([this] { run(); }) {}
    future<void> schedule(Clock::time_point due, function<void()> fn) {
        auto task = make_shared<packaged_task<void()>>(std::move(fn));
        auto result = task->get_future();
        {
            lock_guard<mutex> lock(m);
            if (closing) throw logic_error("closed");
            jobs.push({due,sequence++,task});
        }
        changed.notify_one();
        return result;
    }
    void close() {
        {
            lock_guard<mutex> lock(m);
            closing = true;
        }
        changed.notify_one();
    }
    ~Scheduler() {
        close();
        worker.join(); // Drain accepted jobs at their original deadlines.
    }
};

int main() {
    using namespace chrono_literals;
    vector<int> order;
    future<void> last;
    {
        Scheduler s;
        auto deadline = Clock::now() + 80ms;
        s.schedule(deadline,[&] {
            assert(Clock::now() >= deadline);
            order.push_back(2);
        });
        last = s.schedule(deadline,[&] { order.push_back(3); });
        auto first = s.schedule(deadline-40ms,[&] { order.push_back(1); });
        auto bad = s.schedule(Clock::now(),[] { throw runtime_error("test"); });
        try { bad.get(); assert(false); } catch (const runtime_error&) {}
        first.get();
        s.close();
        try { s.schedule(deadline,[] {}); assert(false); }
        catch (const logic_error&) {}
    }
    last.get();
    assert((order == vector<int>{1,2,3}));
    cout << "23_scheduler.cpp tests passed" << endl;
}
