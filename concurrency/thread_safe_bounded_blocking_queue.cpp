#include <iostream>
#include <queue>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <stdexcept>

using namespace std;

class BlockingQueue {
private:
    queue<int> q;
    int capacity;

    mutex mtx;

    condition_variable notEmpty;
    condition_variable notFull;

public:
    explicit BlockingQueue(int capacity)
        : capacity(capacity) {
        if (capacity <= 0)
            throw invalid_argument("Invalid capacity");
    }

    void enqueue(int element) {
        unique_lock<mutex> lock(mtx);

        notFull.wait(lock, [this]() {
            return q.size() < capacity;
        });

        q.push(element);

        lock.unlock();

        notEmpty.notify_one();
    }

    int dequeue() {
        unique_lock<mutex> lock(mtx);

        notEmpty.wait(lock, [this]() {
            return !q.empty();
        });

        int element = q.front();
        q.pop();

        lock.unlock();

        notFull.notify_one();

        return element;
    }

    int size() {
        lock_guard<mutex> lock(mtx);

        return q.size();
    }
};
