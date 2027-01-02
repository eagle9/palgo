# 20. Snapshot array

**Medium · C++17 interview practice**

## Problem

Implement a fixed-length zero-filled integer array. set(i,v) updates the working version. snap() publishes it and returns sequential IDs starting at zero. get(i,id) reads a published version. Throw out_of_range for invalid indices or unpublished IDs. Assume IDs fit in size_t.

## Example

Write 4 then −2 at index 0 and take two snapshots. Change the working value to 9. Both earlier snapshots still return −2.

## Design notes

Keep one history per index. Overwrite repeated writes in the same version. Binary search for the first change after the requested ID, then step back. If no predecessor exists, return zero.

## Complexity

Amortized O(1) set, O(1) snap and O(log(k+1)) lookup for k changes at that index. Space is O(n + total stored changes).

## Interview follow-up

How could you reclaim history older than the earliest retained snapshot?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 20_snapshot.cpp -o 20_snapshot
./20_snapshot
```
