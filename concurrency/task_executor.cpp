// C++17: g++ -std=c++17 -O2 -Wall -Wextra -pthread task_executor.cpp -o executor
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

// Multiple callers may submit concurrently. The owner must keep the executor
// alive until callers finish and destroy it outside its own worker threads.
class TaskExecutor {
    std::vector<std::thread> workers;          // Fixed set of reusable threads.
    std::queue<std::function<void()>> tasks;  // FIFO of uniform, callable wrappers.
    std::mutex queueMutex;                    // Guards both tasks and stopping.
    std::condition_variable ready;            // Lets idle workers sleep without polling.
    bool stopping = false;                    // Once true, drain accepted work and exit.

    void workerLoop() {
        for (;;) {
            std::function<void()> run; // This worker's next job.
            {
                std::unique_lock<std::mutex> lock(queueMutex);
                // wait releases the mutex while sleeping and reacquires it
                // before rechecking the predicate, even after a spurious wakeup.
                ready.wait(lock, [this] { return stopping || !tasks.empty(); });
                if (stopping && tasks.empty()) return;

                // Claim exactly one job while other workers are excluded.
                run = std::move(tasks.front());
                tasks.pop();
            } // RAII unlocks here so other threads can submit or take jobs.
            run(); // packaged_task stores the return value or exception.
        }
    }

    void joinWorkers() {
        // Never hold queueMutex here. Workers need it to finish draining.
        for (auto& worker : workers) worker.join();
    }

public:
    explicit TaskExecutor(std::size_t count) {
        if (count == 0) throw std::invalid_argument("Need at least one worker");
        workers.reserve(count);
        try {
            for (std::size_t i = 0; i < count; ++i)
                workers.emplace_back([this] { workerLoop(); });
        } catch (...) {
            // If thread creation fails, the destructor won't run.
            // Clean up any already-started threads before propagating the error.
            shutdown();
            joinWorkers();
            throw;
        }
    }

    TaskExecutor(const TaskExecutor&) = delete; //forbid copy construction with another obj
    TaskExecutor& operator=(const TaskExecutor&) = delete;  //forbid copy construction with = obj 

    // Submit a zero-argument callable. Capture inputs in a lambda by value.
    // F&& is a forwarding reference. An lvalue is normally copied into the
    // task, while an rvalue can be moved, including a move-only lambda.
    template<class F>
    auto submit(F&& f) {
        // R is the result of calling the stored callable, e.g. int or void.
        using R = std::invoke_result_t<std::decay_t<F>&>;

        // The task writes to shared state. The future reads that same state.
        // std::forward preserves the caller's lvalue/rvalue category.
        auto task = std::make_shared<std::packaged_task<R()>>(std::forward<F>(f));
        std::future<R> result = task->get_future();

        {
            std::lock_guard<std::mutex> lock(queueMutex);
            // Check and enqueue under one lock so shutdown cannot slip between them.
            if (stopping) throw std::runtime_error("Executor closed");

            // C++17 std::function needs a copyable target. packaged_task is
            // move-only, so capture a copyable shared_ptr. The queue keeps the
            // task alive after submit returns. Only one worker invokes it.
            tasks.emplace([task] { (*task)(); });
        }
        ready.notify_one(); // One new job can occupy one sleeping worker.
        return result;      // The caller can submit more work before calling get().
    }

    // Idempotent and nonblocking with respect to task completion.
    // Existing futures stay valid. Destruction waits for completion.
    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            stopping = true;
        }
        ready.notify_all(); // Even workers with no work left must wake to exit.
    }

    ~TaskExecutor() {
        shutdown();
        joinWorkers();
    }
};

void check(bool passed, const char* name) {
    if (!passed) throw std::logic_error(name);
    std::cout << "PASS: " << name << '\n';
}

int main() {
    using namespace std::chrono_literals;
    TaskExecutor executor(2);

    // Submit both checks before waiting. Each future has its own result type.
    auto latency = executor.submit([] { return 1200; });
    auto version = executor.submit([] { return std::string("2.5"); });
    check(latency.get() == 1200 && version.get() == "2.5", "typed results");

    // A worker must signal the other worker while the first job is active.
    // The timeout bounds failure even if execution accidentally becomes serial.
    std::promise<void> signal, started;
    auto firstStarted = started.get_future();
    auto waiting = executor.submit([gate = signal.get_future(), &started] {
        started.set_value();
        return gate.wait_for(3s) == std::future_status::ready;
    });
    firstStarted.get(); // Ensure the first task has started before queuing the second.
    auto signaling = executor.submit([s = std::move(signal)]() mutable {
        s.set_value();
    });
    signaling.get(); // future<void> still reports completion or exceptions.
    check(waiting.get(), "worker coordination and move-only captures");

    std::future<int> last;
    std::atomic<int> completed{0}; // Count jobs across workers without a data race.
    {
        TaskExecutor pool(2);
        auto failed = pool.submit([] { throw std::runtime_error("timeout"); });
        bool caught = false;
        try { failed.get(); }
        catch (const std::runtime_error& e) { caught = std::string(e.what()) == "timeout"; }
        check(caught, "get rethrows task exception");

        for (int i = 0; i < 1000; ++i)
            pool.submit([&completed] { ++completed; });
        last = pool.submit([] { return 42; });
        pool.shutdown();
        bool rejected = false;
        try { pool.submit([] {}); }
        catch (const std::runtime_error&) { rejected = true; }
        check(rejected, "reject submissions after shutdown");
    } // Destructor joins workers before we inspect the final count.
    check(completed == 1000 && last.get() == 42, "drain and retrieve after destruction");
}
