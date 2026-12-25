# C++ Concurrency Practice Roadmap

## Level 1 — Thread Fundamentals

- [x] **1. Multithreaded counter using mutex** — Shared counter, race conditions, critical sections, `std::mutex`, `std::lock_guard`, `thread::join()`.
- [x] **2. Multithreaded counter using atomic** — `std::atomic<int>`, `load()`, `store()`, `fetch_add()`, atomic read-modify-write.

## Level 2 — Atomic Operations and Synchronization

- [x] **3. Implement a spinlock using atomic_flag** — `test_and_set()`, `clear()`, `std::this_thread::yield()`, acquire-release ordering.
- [x] **4. Implement atomic increment using CAS** — `compare_exchange_strong()`, `compare_exchange_weak()`, retry loops.
- [ ] **5. Implement a thread-safe blocking queue** — `std::mutex`, `std::unique_lock`, `std::condition_variable`, `wait()`, `notify_one()`, spurious wakeups.
- [ ] **6. Implement a producer-consumer system** — Multiple producers and consumers, bounded queues, backpressure, graceful shutdown.

## Level 3 — Asynchronous Programming

- [x] **7. Concurrent asynchronous tool invocations** — `std::async`, `std::future`, `std::launch::async`, `get()`, `wait_for()`, exception propagation.
- [ ] **8. Implement a thread pool from scratch** — Worker threads, task queue, condition variables, task submission, shutdown.
- [ ] **9. Implement a concurrent task executor with futures** — `std::promise`, `std::future`, `std::packaged_task`, asynchronous results, exception handling.

## Level 4 — Advanced Concurrency and System Design

- [ ] **10. Implement a concurrent LRU cache** — Shared data structures, `std::shared_mutex`, reader-writer locks, lock granularity, contention.
- [ ] **11. Implement a DAG-based task scheduler** — Task dependencies, parallel execution, scheduling, failure propagation, cancellation.

---

**Progress:** 5 of 11 problems discussed or demonstrated. Checked items do not necessarily indicate independent implementation or mastery.

**Next problem:** #5 — Implement a thread-safe blocking queue.
