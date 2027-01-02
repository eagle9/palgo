#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <unordered_map>
using namespace std;

class Buddy {
    size_t capacity;
    map<size_t,set<size_t>> holes; // Block size -> sorted free offsets
    unordered_map<size_t,size_t> live; // Offset -> rounded size
public:
    explicit Buddy(size_t n) : capacity(n) {
        if (!n || (n & (n-1))) throw invalid_argument("expected power of two");
        holes[n].insert(0);
    }
    optional<size_t> allocate(size_t bytes) {
        if (!bytes || bytes > capacity) return nullopt;
        auto it = holes.lower_bound(bytes);
        while (it != holes.end() && it->second.empty()) ++it;
        if (it == holes.end()) return nullopt;
        size_t size = it->first;
        size_t start = *it->second.begin();
        it->second.erase(it->second.begin());
        while (size/2 >= bytes) {
            size /= 2;
            holes[size].insert(start+size); // Keep left, return right.
        }
        live[start] = size;
        return start;
    }
    bool release(size_t start) {
        auto it = live.find(start);
        if (it == live.end()) return false;
        size_t size = it->second;
        live.erase(it);
        while (size < capacity) {
            size_t buddy = start ^ size; // Toggle this level's address bit.
            if (!holes[size].erase(buddy)) break;
            start &= ~size; // Parent begins at the lower sibling.
            size *= 2;
        }
        holes[size].insert(start);
        return true;
    }
};

int main() {
    try { Buddy invalid(12); assert(false); } catch (const invalid_argument&) {}
    Buddy a(16);
    assert(!a.allocate(0) && !a.allocate(17));
    assert(a.allocate(3) == 0 && a.allocate(4) == 4);
    assert(a.allocate(4) == 8 && a.allocate(4) == 12);
    assert(!a.allocate(1) && !a.release(1));
    assert(a.release(4) && a.release(8));
    assert(!a.allocate(8)); // Adjacent blocks 4 and 8 are not buddies.
    assert(!a.release(8) && a.release(0) && a.release(12));
    assert(a.allocate(16) == 0 && a.release(0));
    for (size_t i = 0; i < 16; ++i) assert(a.allocate(1) == i);
    for (size_t i = 16; i > 0; --i) assert(a.release(i-1));
    assert(a.allocate(16) == 0);
    cout << "25_buddy.cpp tests passed" << endl;
}
