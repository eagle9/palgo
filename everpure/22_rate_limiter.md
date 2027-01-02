# 22. Token bucket rate limiter

**Medium · C++17 interview practice**

## Problem

Implement a thread-safe TokenBucket(burst, perSecond) with positive integer parameters. Start full. allow(now) consumes one token if available and immediately returns success or failure. Callers supply elapsed milliseconds from one steady-clock origin. Preserve fractional refill, cap at burst and treat stale timestamps as the latest observed time.

## Example

With burst 2 and rate 2 per second, two requests at time zero succeed. A third fails. At 250 ms only half a token exists. At 500 ms one request can pass.

## Design notes

Under one mutex, advance time, refill and consume. Advance the timestamp even when the bucket fills so idle time cannot create extra credit. Tests use simulated time and 20 concurrent clients.

## Complexity

O(1) work and storage per bucket, excluding lock waits. Floating-point arithmetic can round near a token boundary.

## Interview follow-up

How would you use integer token units for exact millisecond accounting?

## Build and run the tests

Run from the extracted directory. Each source has its own main function.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -pthread 22_rate_limiter.cpp -o 22_rate_limiter
./22_rate_limiter
```
