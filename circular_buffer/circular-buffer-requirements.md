# Implement a circular buffer

C++17 interview practice for Everpure

Implement a single-threaded `CircularBuffer` that stores integers in first-in, first-out (FIFO) order. When a read or write reaches the end of the array, continue at the beginning. Reuse positions freed by earlier reads without moving the remaining elements.

## Required interface

| Operation | Expected behavior |
| --- | --- |
| `explicit CircularBuffer(size_t capacity)` | Start empty. Throw `std::invalid_argument` for zero capacity. |
| `bool enqueue(int value)` | Append the value and return true. Return false if full. |
| `bool dequeue(int& value)` | Copy the oldest element into value, remove it, and return true. Return false if empty. |
| `bool front(int& value) const` | Copy the oldest element into value without removing it. Return false if empty and true otherwise. |
| `bool isEmpty() const` | Return true exactly when the buffer contains no elements. |
| `bool isFull() const` | Return true exactly when all positions are occupied. |
| `size_t size() const` | Return the current number of elements. |
| `size_t capacity() const` | Return the original capacity. |

Failed operations must leave the buffer and any output argument unchanged. A full buffer must never overwrite unread data.

## Constraints

- Allocate storage once during construction. Use a fixed-size array or a pre-sized `std::vector<int>`. Do not use `std::queue` or `std::deque`.
- Make all N positions usable, including when N is 1.
- Allow O(N) construction time and O(N) total storage. Each subsequent operation must take O(1) worst-case time and use O(1) extra space.

## Wraparound acceptance test

Use capacity 3. The table lists values in the order they should be read.

| Action | Expected result | Contents, oldest first |
| --- | --- | --- |
| Enqueue 10, 20, 30 | All succeed | 10, 20, 30 |
| Enqueue 40 | Fails because the buffer is full | 10, 20, 30 |
| Dequeue once | Returns 10 through the output argument | 20, 30 |
| Enqueue 40 again | Succeeds by reusing the first position | 20, 30, 40 |
| Read the front twice | Both reads produce 20 | 20, 30, 40 |
| Dequeue three times | Produces 20, 30, 40 in order | Empty |
| Dequeue again | Fails and leaves the output unchanged | Empty |

## Additional tests

- Verify that construction with capacity zero throws the specified exception.
- Fill, drain, and refill a capacity-one buffer.
- Call front on an empty buffer and verify that the output remains unchanged.
- Repeat enough inserts and removals to wrap both indices several times. Include duplicates, zero, and negative integers. Check FIFO order, size, and full and empty status after each operation.
