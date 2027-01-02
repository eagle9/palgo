#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>
using namespace std;

class SnapshotArray {
    using Change = pair<size_t,int>;
    vector<vector<Change>> history;
    size_t current = 0; // Writes belong to the next unpublished snapshot.
public:
    explicit SnapshotArray(size_t n) : history(n) {}
    void set(size_t index, int value) {
        auto& h = history.at(index);
        if (!h.empty() && h.back().first == current)
            h.back().second = value;
        else
            h.emplace_back(current,value);
    }
    size_t snap() { return current++; }
    int get(size_t index, size_t id) const {
        if (id >= current) throw out_of_range("unpublished snapshot");
        const auto& h = history.at(index);
        // First change strictly AFTER id. Its predecessor is visible.
        auto it = upper_bound(h.begin(), h.end(), id,
            [](size_t version, const Change& c) { return version < c.first; });
        return it == h.begin() ? 0 : prev(it)->second;
    }
};

int main() {
    SnapshotArray a(2);
    assert(a.snap() == 0);
    a.set(0,4);
    a.set(0,-2);
    assert(a.snap() == 1 && a.snap() == 2);
    a.set(0,9);
    assert(a.get(0,0) == 0 && a.get(0,1) == -2);
    assert(a.get(0,2) == -2 && a.get(1,2) == 0);
    try { a.get(0,3); assert(false); } catch (const out_of_range&) {}
    assert(a.get(0,a.snap()) == 9);
    try { a.set(2,1); assert(false); } catch (const out_of_range&) {}
    cout << "20_snapshot.cpp tests passed" << endl;
}
