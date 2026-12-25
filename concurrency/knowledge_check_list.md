# C++ Concurrency Knowledge Checklist

Checked items indicate topics already discussed, not necessarily independently mastered.

## 1. Thread Management

- [x] `std::thread`
- [x] `join()` and `detach()`
- [x] `std::this_thread`
- [x] `sleep_for()` and `yield()`

## 2. Synchronization

- [x] `std::mutex`
- [x] `std::lock_guard`
- [ ] `std::unique_lock`
- [ ] `std::scoped_lock`
- [ ] `std::condition_variable`
- [ ] `std::shared_mutex`

## 3. Atomic Operations

- [x] `std::atomic`
- [x] `load()` and `store()`
- [x] `exchange()`
- [x] `fetch_add()` and `fetch_sub()`
- [x] Compare-and-swap (CAS)
- [x] `std::atomic_flag`

## 4. Asynchronous Programming

- [x] `std::async`
- [x] `std::future`
- [ ] `std::promise`
- [ ] `std::packaged_task`
- [ ] C++20 coroutines

## 5. Memory Model

- [ ] Data races
- [ ] Happens-before
- [ ] Memory visibility
- [ ] `memory_order_relaxed`
- [ ] `memory_order_acquire`
- [ ] `memory_order_release`
- [ ] `memory_order_seq_cst`

## 6. Advanced Concepts

- [ ] Deadlock
- [ ] Livelock
- [ ] Starvation
- [ ] False sharing
- [ ] Cache coherence
- [ ] Lock-free programming
- [ ] Backpressure
- [ ] ThreadSanitizer
