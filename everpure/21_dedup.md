# 21. File deduplication

**Medium · C++17 interview practice**

## Problem

Implement duplicates(files) over unique path and binary-content pairs already in memory. Return groups of at least two byte-identical files. Sort paths inside each group and sort the groups lexicographically. Include empty files. Do not modify or delete files.

## Example

Files a and z are empty, p and q contain abc, and x contains abd. Return [[a,z],[p,q]]. Embedded zero bytes count toward equality.

## Design notes

Borrow content with string_view while the input remains alive. The hash table checks byte equality on collisions. The test forces every hash to zero to exercise this guarantee.

## Complexity

For B content bytes and n files, expected O(B + n log n) time with bounded path lengths. Collisions can cause quadratic comparisons. Extra space is O(n) plus copied paths.

## Interview follow-up

How would you group large disk files by size, stream their contents and verify matches with bounded memory?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 21_dedup.cpp -o 21_dedup
./21_dedup
```
