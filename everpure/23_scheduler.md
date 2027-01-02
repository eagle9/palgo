# 23. Delayed task scheduler

**Hard · C++17 interview practice**

## Problem

Implement schedule(deadline, callback) returning future<void>. Use one worker and absolute steady-clock deadlines. Run accepted jobs no earlier than their deadline in earliest-deadline order, breaking ties by insertion order. Callbacks run to completion. close() rejects new work with logic_error. Destruction drains accepted jobs and joins the worker.

## Example

Submit two jobs for the same deadline, then one due earlier. If all are queued before execution, the third runs first. An exception should reach its future while the worker continues.

## Design notes

Keep a min-heap under a mutex. Wake the worker on submission and recheck the heap after every wakeup. Execute callbacks outside the lock. Destroy the scheduler from its owning thread. A callback waiting for another job on this worker would deadlock.

## Complexity

O(log n) heap work per insertion or removal and O(n) queued storage. Shutdown can wait until the last deadline and callback completion.

## Interview follow-up

How would you add cancellation while ensuring every future becomes ready?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 23_scheduler.cpp -o 23_scheduler
./23_scheduler
```
