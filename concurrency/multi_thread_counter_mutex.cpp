#include <iostream>
#include <thread>
#include <mutex>
#include <vector>

using namespace std;

int counter = 0;
mutex mtx;

void increment(int n) {
    for (int i = 0; i < n; ++i) {
        lock_guard<mutex> lock(mtx);
        ++counter;
    }
}

int main() {
    const int numThreads = 4;
    const int iterations = 100000;

    vector<thread> threads;

    // Create and start threads
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back(increment, iterations);
    }

    // Wait for all threads to finish
    for (auto& t : threads) {
        t.join();
    }

    cout << "Counter: " << counter << endl;

    return 0;
}
