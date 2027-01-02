#ifdef NDEBUG
#undef NDEBUG // Keep the embedded test assertions active.
#endif
#include <cassert>
#include <cstddef>
#include <iostream>
#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
using namespace std;
using Files = vector<pair<string,string>>; // Unique path and binary contents
using Groups = vector<vector<string>>;

template<class Hash = hash<string_view>>
Groups duplicates(const Files& files, Hash digest = {}) {
    // string_view keys borrow immutable input bytes. Equality checks every
    // candidate with the same hash, so collisions cannot merge distinct files.
    unordered_map<string_view,vector<string>,Hash> groups(0,digest);
    for (const auto& [path,bytes] : files) groups[bytes].push_back(path);
    Groups result;
    for (auto& item : groups) {
        auto& paths = item.second;
        if (paths.size() < 2) continue;
        sort(paths.begin(),paths.end());
        result.push_back(std::move(paths));
    }
    sort(result.begin(),result.end());
    return result;
}

int main() {
    assert(duplicates({}).empty());
    Files files{{"z",""},{"a",""},{"q","abc"},{"p","abc"},{"x","abd"},
                {"b",string("a\0b",3)},{"c",string("a\0c",3)}};
    Groups expected{{"a","z"},{"p","q"}};
    assert(duplicates(files) == expected);
    auto constantHash = [](string_view) -> size_t { return 0; };
    assert(duplicates(files, constantHash) == expected);
    assert(duplicates({{"only","abc"}}).empty());
    cout << "21_dedup.cpp tests passed" << endl;
}
