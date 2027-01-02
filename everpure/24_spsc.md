# 24. Single-producer single-consumer lock-free queue

**Hard · C++17 interview practice**

## Problem

Implement SpscQueue<N> with positive compile-time capacity N. Exactly one producer calls push(int) and one consumer calls pop(int&). Return false on full or empty without blocking. A failed pop leaves its output unchanged. Preserve FIFO order without locks or allocation during operations.

## Example

For capacity two, push 1 and 2. Push 3 fails. Pop 1, then push 3. The remaining values are 2 and 3. The stress test checks 100,000 transfers.

## Design notes

Use N+1 slots so equal indices always mean empty. The producer publishes a completed write with a release store to tail. The consumer acquires tail before reading. The reverse handshake on head protects slot reuse. Each side reads its own index with relaxed ordering.

## Complexity

O(1) work per attempt and O(N) storage. The program requires always-lock-free atomic<size_t> on the target platform.

## Interview follow-up

Why would two producers invalidate the single-writer argument?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 24_spsc.cpp -o 24_spsc
./24_spsc
```
