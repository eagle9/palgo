#include <iostream>
#include <utility>
#include <vector>

using namespace std;

enum class State { Unvisited, Visiting, Done };

static bool dfs(int u, const vector<vector<int>>& graph, vector<State>& state) {
    state[u] = State::Visiting;  // On the current DFS path.

    for (int v : graph[u]) {
        // Returning to an ancestor (or ourselves) closes a directed cycle.
        if (state[v] == State::Visiting) {
            return true;
        }
        // A Done node can be shared by multiple branches without a cycle.
        if (state[v] == State::Unvisited && dfs(v, graph, state)) {
            return true;
        }
    }

    state[u] = State::Done;  // All dependencies have been checked.
    return false;
}

// Assumes valid thread IDs. Time O(n + E), space O(n + E) including graph.
bool hasDeadlock(int n, const vector<pair<int, int>>& waits) {
    vector<vector<int>> graph(n);
    for (const auto& [waiter, owner] : waits) {
        graph[waiter].push_back(owner);
    }

    vector<State> state(n, State::Unvisited);
    // A cycle may be unreachable from thread 0.
    for (int u = 0; u < n; ++u) {
        if (state[u] == State::Unvisited && dfs(u, graph, state)) {
            return true;
        }
    }
    return false;
}

int main() {
    int total = 0;
    int failed = 0;
    auto check = [&](const char* name, int n, const vector<pair<int, int>>& waits,
                     bool expected) {
        ++total;
        bool actual = hasDeadlock(n, waits);
        if (actual != expected) {
            ++failed;
            cerr << boolalpha << "FAIL " << name << " expected " << expected
                 << ", got " << actual << '\n';
        } else {
            cout << "PASS " << name << '\n';
        }
    };

    check("Empty graph", 0, {}, false);
    check("Idle threads", 4, {}, false);
    check("Self wait", 1, {{0,0}}, true);
    check("Mutual wait", 2, {{0,1}, {1,0}}, true);
    check("Open chain", 3, {{0,1}, {1,2}}, false);
    check("Shared dependency", 4, {{0,1}, {0,2}, {1,3}, {2,3}}, false);
    check("Disconnected cycle", 5, {{0,1}, {2,3}, {3,4}, {4,2}}, true);
    check("Duplicate edge", 2, {{0,1}, {0,1}}, false);
    check("Cycle on second branch", 4, {{0,1}, {0,2}, {2,3}, {3,2}}, true);

    vector<pair<int, int>> chain;
    for (int i = 0; i < 999; ++i) {
        chain.emplace_back(i, i + 1);
    }
    check("Long chain", 1000, chain, false);
    chain.emplace_back(999, 0);
    check("Long cycle", 1000, chain, true);

    cout << total - failed << "/" << total << " tests passed\n";
    return failed == 0 ? 0 : 1;
}
