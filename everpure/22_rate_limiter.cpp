#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>
using namespace std;

class TokenBucket {
    mutex m;
    const unsigned capacity, rate;
    double tokens;
    chrono::milliseconds last{0};
public:
    TokenBucket(unsigned burst, unsigned perSecond)
        : capacity(burst), rate(perSecond), tokens(burst) {
        if (!burst || !rate) throw invalid_argument("zero capacity or rate");
    }
    // Inject elapsed time since a common steady-clock origin for repeatable tests.
    bool allow(chrono::milliseconds now) {
        lock_guard<mutex> lock(m);
        if (now > last) {
            double seconds = chrono::duration<double>(now-last).count();
            tokens = min<double>(capacity, tokens + seconds * rate);
            last = now; // Never move backward when callers arrive out of order.
        }
        if (tokens < 1) return false;
        --tokens;
        return true;
    }
};

int main() {
    using namespace chrono_literals;
    TokenBucket b(2,2);
    assert(b.allow(0ms) && b.allow(0ms) && !b.allow(0ms));
    assert(!b.allow(250ms) && b.allow(500ms));
    assert(!b.allow(0ms) && !b.allow(500ms));
    assert(b.allow(10s) && b.allow(10s) && !b.allow(10s));
    TokenBucket shared(7,1);
    atomic<int> accepted{0};
    vector<thread> clients;
    for (int i = 0; i < 20; ++i)
        clients.emplace_back([&] { if (shared.allow(0ms)) ++accepted; });
    for (auto& t : clients) t.join();
    assert(accepted == 7);
    cout << "22_rate_limiter.cpp tests passed" << endl;
}
