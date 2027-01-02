# 18. Merge overlapping storage ranges

**Medium · C++17 interview practice**

## Problem

Implement mergeRanges(input) for unsigned 64-bit byte offsets. Each pair represents [start, end), excluding end. Return sorted maximal ranges covering exactly the input bytes. Merge touching ranges, ignore empty ranges and throw invalid_argument for reversed endpoints. Preserve the caller's input.

## Example

[8,10), [1,5), [4,8), [2,3) produce [1,10). The nested range cannot shrink the current end.

## Design notes

Sort by start. Only the last output range can still grow. Compare directly with its exclusive end to avoid overflow at UINT64_MAX.

## Complexity

O(n log n) time and O(n) space for the copy and result.

## Interview follow-up

How would you process a stream already sorted by start?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 18_ranges.cpp -o 18_ranges
./18_ranges
```
