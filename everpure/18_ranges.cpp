#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>
using namespace std;
using Ranges = vector<pair<uint64_t, uint64_t>>;

Ranges mergeRanges(Ranges input) {
    sort(input.begin(), input.end());
    Ranges result;
    for (auto [start, end] : input) {
        if (start > end) throw invalid_argument("reversed range");
        if (start == end) continue;
        // Equality means adjacent extents. No end + 1 arithmetic needed.
        if (result.empty() || start > result.back().second)
            result.emplace_back(start, end);
        else
            result.back().second = max(result.back().second, end);
    }
    return result;
}

int main() {
    assert(mergeRanges({}).empty());
    Ranges input{{8,10},{1,5},{4,8},{2,3},{1,5},{11,11},{12,14}};
    Ranges expected{{1,10},{12,14}};
    assert(mergeRanges(input) == expected);
    assert(mergeRanges(expected) == expected);
    Ranges large{{0,UINT64_MAX}};
    assert(mergeRanges({{0,1},{1,UINT64_MAX}}) == large);
    try { mergeRanges({{4,3}}); assert(false); }
    catch (const invalid_argument&) {}
    cout << "18_ranges.cpp tests passed" << endl;
}
