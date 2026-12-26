/*
 * Problem: Implement Atomic Increment Using CAS
 *
 * Purpose:
 *   This is a concurrency training exercise to implement a DIY
 *   version of fetch_add(1) using CAS (Compare-And-Swap).
 *
 * Analogy: Two bank employees updating a shared bank account.
 *
 *   Initial balance: $1000
 *   Alice and Bob each want to deposit $100.
 *
 *   1. Both read the current balance ($1000).
 *   2. Both calculate the desired balance ($1100).
 *   3. Alice executes CAS(1000, 1100) and succeeds.
 *   4. Bob executes CAS(1000, 1100) and fails because
 *      the balance has already changed to $1100.
 *   5. CAS automatically updates Bob's expected value to $1100.
 *   6. Bob recalculates his desired balance ($1200).
 *   7. Bob executes CAS(1100, 1200) and succeeds.
 *
 *   Final balance: $1200. No deposit is lost.
 *
 * CAS (Compare-And-Swap):
 *   C - Compare the current value with the expected value.
 *   A - And, as part of the same atomic operation,
 *   S - Swap the current value with the desired value if successful.
 *
 *   Read, compare, and conditional write are atomic together.
 *
 * Parameters:
 *   expected (pass by reference):
 *     Input:  The value we expect the atomic variable to hold.
 *     Output: On failure, receives the observed value for retry.
 *
 *   desired (pass by value):
 *     The new value we want to write.
 *
 * Weak vs. Strong CAS:
 *
 *   compare_exchange_weak():
 *     - Can fail even when current == expected (spurious failure).
 *     - Prefer when the caller already has a retry loop.
 *     - May be more efficient on certain CPU architectures.
 *
 *   compare_exchange_strong():
 *     - Does not allow spurious failure.
 *     - Prefer for a one-time attempt where failure must indicate
 *       a value mismatch.
 *     - May retry internally to eliminate spurious failures.
 *
 *   Both provide the same atomicity guarantees.
 *   Weak does NOT mean weaker atomicity or memory ordering.
 *
 * CAS vs. Mutex:
 *   Mutex: Pessimistic concurrency control.
 *     Lock first, then read, calculate, and update.
 *
 *   CAS: Optimistic concurrency control.
 *     Read and calculate without locking.
 *     Verify and update atomically.
 *     Retry if unsuccessful.
 */

#include <atomic>

using namespace std;

class AtomicCounter {
private:
    atomic<int> counter;

public:
    explicit AtomicCounter(int initial = 0)
        : counter(initial) {}

    void increment() {
        // Read the current value optimistically.
        int expected = counter.load();

        // Atomically compare and conditionally update.
        //
        // Success:
        //   counter = expected + 1
        //   Return true and exit the loop.
        //
        // Failure:
        //   expected = observed counter value
        //   Return false and retry.
        //
        // desired (expected + 1) is recalculated on each retry.

        while (!counter.compare_exchange_weak(
            expected, expected + 1)) {
            // Empty loop body:
            // CAS failure automatically prepares the next retry.
        }
    }

    int get() const {
        return counter.load();
    }
};
