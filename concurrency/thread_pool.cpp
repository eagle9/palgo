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
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex mutex;
    std::condition_variable ready;
    bool stopping = false; // Protected by mutex, just like tasks.
    std::once_flag shutdownOnce;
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
    template<class F>
    auto submit(F&& f) {
        using Result = std::invoke_result_t<std::decay_t<F>&>;
        // packaged_task stores either the return value or the exception.
        // shared_ptr makes the queue's wrapper copyable for std::function.
        auto job = std::make_shared<std::packaged_task<Result()>>(
            std::forward<F>(f));
        auto result = job->get_future();
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (stopping) throw std::runtime_error("Pool is shutting down");
            tasks.emplace([job] { (*job)(); });
        }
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
