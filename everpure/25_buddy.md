# 25. Buddy memory allocator

**Hard · C++17 interview practice**

## Problem

Simulate a positive power-of-two arena in bytes. Reject invalid capacity. allocate(bytes) returns an optional offset. Round up to a power of two, choose the smallest available fitting block and break ties by lowest address. Split toward the left. Return nullopt for zero, oversize or exhausted requests. release(offset) accepts only live starts and merges free buddies recursively.

## Example

In 16 bytes, allocate four 4-byte blocks. Free offsets 4 and 8. They touch but belong to different 8-byte parents. An 8-byte request still fails. Freeing 0 and 12 restores the whole arena.

## Design notes

Track free offsets by size and remember the rounded size of every live block. XOR the offset with the size to locate the sibling. Merge only if that exact sibling is free at this level. Offsets model addresses and no payload bytes are stored.

## Complexity

For capacity C, at most log₂ C splits or merges occur. Ordered sets give O(log²(C+1)) work per operation assuming average constant-time live-map access. Metadata uses O(C) worst-case space.

## Interview follow-up

How much internal fragmentation can a request just above a power of two cause?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 25_buddy.cpp -o 25_buddy
./25_buddy
```
