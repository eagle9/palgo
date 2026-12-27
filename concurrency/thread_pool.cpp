// clang++ -std=c++17 -Wall -Wextra -pthread thread_pool.cpp -o pool && ./pool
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
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {

    // Each thread runs workerLoop() repeatedly. Keep its handle so shutdown() can join it.
    std::vector<std::thread> workers;

    // FIFO queue of pending work. Workers call task() with no arguments.
    // Results and exceptions reach callers through futures. Completion order can vary.
    std::queue<std::function<void()>> tasks;

    // Protects both tasks and stopping. Workers release it before executing user code
    // so other workers can dequeue tasks while a task runs.
    std::mutex mutex;

    // Idle workers wait here until stopping or work is available.
    // submit() wakes one worker. shutdown() wakes all so even idle workers can exit.
    std::condition_variable ready;

    // Set under the mutex to reject new submissions. Workers drain queued tasks before exiting.
    bool stopping = false; // Protected by mutex, just like tasks.

    // call_once uses this per-pool flag to prevent concurrent or repeated joins.
    std::once_flag shutdownOnce;

    // Each worker records its pool here to detect attempts to join itself.
    // inline allows this definition in a header. static makes it a class member independent of pool instances.
    // thread_local gives each thread its own non-owning pointer. It starts null until workerLoop() sets it.
    inline static thread_local ThreadPool* currentPool = nullptr;

    void workerLoop() {
        currentPool = this;
        while (true) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex);
                // Sleep with the mutex released. Reacquire before checking again.
                ready.wait(lock, [this] {
                    return stopping || !tasks.empty();
                });

                // During shutdown, finish all accepted work before exiting.
                if (stopping && tasks.empty()) return;

                task = std::move(tasks.front());
                tasks.pop();
            } // Release the mutex so other workers can dequeue tasks.
            task();
        }
    }

public:
    explicit ThreadPool(std::size_t count) {
        if (count == 0) throw std::invalid_argument("Need at least one worker");
        workers.reserve(count);
        try {
            for (std::size_t i = 0; i < count; ++i)
                workers.emplace_back([this] { workerLoop(); });
        } catch (...) {
            shutdown(); // Join any workers that started successfully.
            throw;
        }
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Submit a zero-argument callable. Capture arguments in a lambda.
    // Example: pool.submit([] { return 42; }) returns a std::future<int>.
    // F is the callable's deduced type. F&& is a forwarding reference, so
    // callers can pass a named task (lvalue) or a temporary lambda (rvalue).
    template<class F>
    auto submit(F&& f) {
        // 1. Find the return type at compile time without running the task.
        //    decay_t<F> is the type stored by value inside packaged_task.
        //    The & models calling that stored object as an lvalue.
        //    invoke_result_t asks what calling it with no arguments returns.
        //    In the example, Result is int.
        using Result = std::invoke_result_t<std::decay_t<F>&>;

        // 2. Package the callable. The named expression f is an lvalue.
        //    forward<F> preserves how the caller passed it, so the package
        //    can copy a named task or move from a temporary.
        //    packaged_task is move-only. A shared_ptr lets the queue's
        //    std::function hold a copyable lambda that keeps the job alive.
        auto job = std::make_shared<std::packaged_task<Result()>>(
            std::forward<F>(f));

        // 3. Get the caller's handle to the shared result before enqueueing.
        //    A worker can start as soon as we release the queue mutex.
        auto result = job->get_future();

        {
            // 4. Check and enqueue under one lock so shutdown cannot set
            //    stopping between the check and insertion.
            std::lock_guard<std::mutex> lock(mutex);
            if (stopping) throw std::runtime_error("Pool is shutting down");

            // 5. Enqueue a void() wrapper. [job] copies the shared pointer.
            //    Later, the worker calls the wrapper. *job accesses the
            //    packaged_task and the final () invokes it. The package
            //    stores 42 (or an exception) for the caller's future.
            tasks.emplace([job] { (*job)(); });
        }

        // 6. Wake one idle worker after unlocking. Return the future without
        //    waiting for completion. The caller can use get() to wait and
        //    retrieve the value or rethrow the task's exception.
        ready.notify_one();
        return result;
    }

    void shutdown() {
        if (currentPool == this)
            throw std::logic_error("A worker cannot join its own pool");
        std::call_once(shutdownOnce, [this] {
            {
                std::lock_guard<std::mutex> lock(mutex);
                stopping = true;
            }
            ready.notify_all();
            // Never hold the queue mutex while waiting for workers to exit.
            for (auto& worker : workers) worker.join();
        });
    }

    // The owner must destroy the pool outside its workers.
    ~ThreadPool() { shutdown(); }
};

void check(bool ok, const char* name) {
    if (!ok) throw std::runtime_error(name);
    std::cout << "PASS  " << name << '\n';
}

int main() {
    using namespace std::chrono_literals;
    ThreadPool pool(2);
    auto answer = pool.submit([x = 21] { return x * 2; });
    check(answer.get() == 42, "Return value");

    // Both workers must start before either task can finish.
    std::promise<void> release, startedA, startedB;
    auto gate = release.get_future().share();
    auto a = pool.submit([&] { startedA.set_value(); gate.wait(); });
    auto b = pool.submit([&] { startedB.set_value(); gate.wait(); });
    auto deadline = std::chrono::steady_clock::now() + 5s;
    bool overlap = startedA.get_future().wait_until(deadline) == std::future_status::ready
                && startedB.get_future().wait_until(deadline) == std::future_status::ready;
    release.set_value();
    a.get();
    b.get();
    check(overlap, "Two tasks running concurrently");

    auto failure = pool.submit([] { throw std::domain_error("Tool failed"); });
    bool caught = false;
    try { failure.get(); } catch (const std::domain_error&) { caught = true; }
    check(caught && pool.submit([] { return true; }).get(), "Exception isolation");

    std::atomic<int> count{0};
    for (int i = 0; i < 1000; ++i)
        pool.submit([&] { ++count; });
    pool.shutdown();
    pool.shutdown();
    check(count == 1000, "Drain 1000 tasks and safely repeat shutdown");

    bool rejected = false;
    try { pool.submit([] {}); } catch (const std::runtime_error&) { rejected = true; }
    check(rejected, "Reject submissions after shutdown");

    std::vector<int> order;
    {
        ThreadPool single(1);
        for (int i = 0; i < 3; ++i)
            single.submit([&, i] { order.push_back(i); });
    }
    check(order == std::vector<int>{0, 1, 2}, "Single-worker FIFO and destructor shutdown");

    bool invalid = false;
    try { ThreadPool empty(0); } catch (const std::invalid_argument&) { invalid = true; }
    check(invalid, "Reject zero workers");
}
