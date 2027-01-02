#include <iostream>
#include <vector>
#include <stdexcept>
#include <cassert>

using namespace std;

class CircularBuffer {
private:
    // Preallocated fixed-capacity storage.
    vector<int> buffer;

    // Next position to read.
    size_t head = 0;

    // Next position to write.
    size_t tail = 0;

    // Number of valid elements.
    size_t count = 0;

public:
    explicit CircularBuffer(size_t capacity)
        : buffer(capacity) {
        if (capacity == 0) {
            throw invalid_argument("Capacity must be positive");
        }
    }

    bool enqueue(int value) {
        if (isFull()) {
            return false;
        }

        buffer[tail] = value;

        // Advance write position and wrap around.
        tail = (tail + 1) % buffer.size();

        ++count;

        return true;
    }

    bool dequeue(int& value) {
        if (isEmpty()) {
            return false;
        }

        value = buffer[head];

        // Advance read position and wrap around.
        head = (head + 1) % buffer.size();

        --count;

        return true;
    }

    bool front(int& value) const {
        if (isEmpty()) {
            return false;
        }

        value = buffer[head];

        return true;
    }

    bool isEmpty() const {
        return count == 0;
    }

    bool isFull() const {
        return count == buffer.size();
    }

    size_t size() const {
        return count;
    }

    size_t capacity() const {
        return buffer.size();
    }
};
int main() {
    CircularBuffer cb(3);
    int value;

    // Test 1: Initial state
    assert(cb.isEmpty());
    assert(!cb.isFull());
    assert(cb.size() == 0);

    cout << "Test 1 PASSED: Initial state\n";

    // Test 2: Enqueue until full
    assert(cb.enqueue(10));
    assert(cb.enqueue(20));
    assert(cb.enqueue(30));

    assert(cb.isFull());
    assert(cb.size() == 3);

    cout << "Test 2 PASSED: Enqueue\n";

    // Test 3: Overflow
    assert(!cb.enqueue(40));

    cout << "Test 3 PASSED: Overflow\n";

    // Test 4: FIFO ordering
    assert(cb.dequeue(value));
    assert(value == 10);

    assert(cb.dequeue(value));
    assert(value == 20);

    cout << "Test 4 PASSED: FIFO ordering\n";

    // Test 5: Wrap around
    assert(cb.enqueue(40));
    assert(cb.enqueue(50));

    assert(cb.isFull());

    assert(cb.dequeue(value));
    assert(value == 30);

    assert(cb.dequeue(value));
    assert(value == 40);

    assert(cb.dequeue(value));
    assert(value == 50);

    cout << "Test 5 PASSED: Wrap around\n";

    // Test 6: Underflow
    assert(cb.isEmpty());
    assert(!cb.dequeue(value));

    cout << "Test 6 PASSED: Underflow\n";

    // Test 7: Front without removal
    assert(cb.enqueue(100));
    assert(cb.front(value));
    assert(value == 100);
    assert(cb.size() == 1);

    cout << "Test 7 PASSED: Front\n";

    // Test 8: Capacity of one
    CircularBuffer single(1);

    assert(single.enqueue(99));
    assert(single.isFull());
    assert(!single.enqueue(100));

    assert(single.dequeue(value));
    assert(value == 99);
    assert(single.isEmpty());

    cout << "Test 8 PASSED: Capacity one\n";

    // Test 9: Repeated wrap around
    CircularBuffer repeated(5);

    for (int i = 0; i < 100000; ++i) {
        assert(repeated.enqueue(i));
        assert(repeated.dequeue(value));
        assert(value == i);
    }

    cout << "Test 9 PASSED: Repeated wrap around\n";

    // Test 10: Invalid capacity
    bool exceptionThrown = false;

    try {
        CircularBuffer invalid(0);
    } catch (const invalid_argument&) {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    cout << "Test 10 PASSED: Invalid capacity\n";

    cout << "\nAll tests passed!\n";

    return 0;
}
