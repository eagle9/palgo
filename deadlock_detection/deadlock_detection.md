# 14. Deadlock detection

**Medium** · Directed graphs · Depth-first search · Cycle detection

Thread 0 holds mutex A and waits for mutex B. Thread 1 holds B and waits for A. Neither can reach the code that releases its mutex. How would you detect this situation among hundreds of threads?

## Task

Implement the following C++17 function using a directed graph and DFS.

```cpp
bool hasDeadlock(int n, const std::vector<std::pair<int, int>>& waits);
```

You receive a snapshot of n threads numbered 0 through n − 1. Each pair (u, v) means thread u must wait for thread v to make progress. Draw the edge from the waiter to the thread it needs.

Assume every listed dependency must clear before a thread can proceed. There are no timeouts or external interventions. Return true if any group of threads is trapped in a circular wait, including a thread waiting on itself. Otherwise return false.

Analyze the snapshot without starting threads or acquiring locks.

## Examples

| n | waits | Result | Reason |
|---|---|---|---|
| 2 | [(0,1), (1,0)] | true | Each thread needs the other. |
| 3 | [(0,1), (1,2)] | false | Thread 2 can finish first, then 1, then 0. |
| 4 | [(0,1), (0,2), (1,3), (2,3)] | false | Both branches depend on 3. Thread 3 can finish first. |
| 5 | [(0,1), (2,3), (3,4), (4,2)] | true | The cycle 2 → 3 → 4 → 2 is unreachable from 0. |

## Constraints

- 0 ≤ n ≤ 1,000 and 0 ≤ E ≤ 100,000, where E is the number of pairs.
- All IDs are valid. Duplicate pairs are allowed.
- Aim for O(n + E) time and O(n + E) space including the graph.

## Interview follow-ups

1. Why can a single visited flag give a false positive in the third example?
2. How would you return the IDs forming one cycle?
3. How would you handle a chain too deep for recursive DFS?

## Run the reference tests

```bash
clang++ -std=c++17 -Wall -Wextra -pedantic deadlock_detection.cpp -o deadlock_detection
./deadlock_detection
```
