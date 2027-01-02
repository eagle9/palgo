# 19. Counting semaphore

**Medium · C++17 interview practice**

## Problem

Build Semaphore(capacity, initial) with positive capacity and initial permits between zero and capacity. Reject invalid counts. acquire() blocks until it consumes one permit. tryAcquire() returns false immediately if none are available. release() adds one permit or returns false at capacity. No FIFO guarantee is required.

## Example

With three permits, three clients can enter. A fourth waits until someone releases a permit. The test counts active clients over 4,000 acquisitions.

## Design notes

Protect every count check and update with the same mutex. The predicate handles spurious wakeups and competition after notification. Unlock before notifying one waiter. Keep the semaphore alive until all users finish.

## Complexity

O(1) state and constant work per check. Blocking time is unbounded.

## Interview follow-up

How would you implement acquireUntil without extending a timeout after each wakeup?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 19_semaphore.cpp -o 19_semaphore
./19_semaphore
```
