
/*
 * Concurrent Asynchronous Tool Invocations
 *
 * Training objectives:
 *
 * 1. Understand std::async and std::future.
 * 2. Execute independent tools concurrently.
 * 3. Separate task submission from result collection.
 * 4. Handle individual tool failures.
 *
 * Practical use case:
 * An AI infrastructure troubleshooting agent invokes
 * multiple tools to collect metrics, deployment history
 * and application logs concurrently.
 *
 * Analogy:
 * A manager assigns three independent tasks to three
 * employees without waiting for each task to finish.
 * After assigning all tasks, the manager collects
 * their reports.
 */

#include <iostream>
#include <vector>
#include <string>
#include <functional>
#include <future>
#include <thread>
#include <chrono>
#include <cassert>
#include <stdexcept>

using namespace std;
using namespace std::chrono;

// A tool consists of a name and a callable function.
struct Tool {
    string name;
    function<string()> invoke;
};

// Result of an individual tool invocation.
struct ToolResult {
    string name;
    bool success;
    string output;
};

class ToolExecutor {
public:
    vector<ToolResult> execute(
        const vector<Tool>& tools) {

        vector<future<ToolResult>> futures;
        vector<ToolResult> results;

        // Phase 1: Launch ALL tools concurrently.
        for (const auto& tool : tools) {

            futures.push_back(
                async(launch::async, [tool]() -> ToolResult {

                    try {
                        return {
                            tool.name,
                            true,
                            tool.invoke()
                        };
                    }
                    catch (const exception& e) {
                        return {
                            tool.name,
                            false,
                            e.what()
                        };
                    }
                    catch (...) {
                        return {
                            tool.name,
                            false,
                            "Unknown tool error"
                        };
                    }
                })
            );
        }

        // Phase 2: Collect results.
        // get() blocks if the result is not ready.
        // Other tools continue running concurrently.
        for (auto& f : futures) {
            results.push_back(f.get());
        }

        return results;
    }
};


// ==========================================
// Simulated infrastructure tools
// ==========================================

string getMetrics() {
    this_thread::sleep_for(milliseconds(400));
    return "CPU: 95%, P99 latency: 1200ms";
}

string getDeployments() {
    this_thread::sleep_for(milliseconds(300));
    return "Version 2.5 deployed recently";
}

string getLogs() {
    this_thread::sleep_for(milliseconds(200));
    return "Database connection timeout";
}

string failingTool() {
    this_thread::sleep_for(milliseconds(100));
    throw runtime_error("Service unavailable");
}


// ==========================================
// Test 1: Practical agent use case
// ==========================================

void testConcurrentExecution() {

    ToolExecutor executor;

    vector<Tool> tools = {
        {"Metrics", getMetrics},
        {"Deployments", getDeployments},
        {"Logs", getLogs}
    };

    auto start = steady_clock::now();

    auto results = executor.execute(tools);

    auto elapsed = duration_cast<milliseconds>(
        steady_clock::now() - start
    ).count();

    assert(results.size() == 3);

    for (const auto& result : results) {
        assert(result.success);

        cout << result.name << ": "
             << result.output << endl;
    }

    cout << "Concurrent execution: "
         << elapsed << " ms" << endl;

    cout << "Test 1 PASSED\n\n";
}


// ==========================================
// Test 2: Individual tool failure
// ==========================================

void testToolFailure() {

    ToolExecutor executor;

    vector<Tool> tools = {
        {"Metrics", getMetrics},
        {"BrokenTool", failingTool},
        {"Logs", getLogs}
    };

    auto results = executor.execute(tools);

    assert(results.size() == 3);

    assert(results[0].success);
    assert(!results[1].success);
    assert(results[2].success);

    assert(results[1].output ==
           "Service unavailable");

    cout << "Test 2 PASSED: Failure isolation\n\n";
}


// ==========================================
// Test 3: Preserve invocation order
// ==========================================

void testResultOrder() {

    ToolExecutor executor;

    vector<Tool> tools = {
        {"SlowTool", getMetrics},
        {"FastTool", getLogs}
    };

    auto results = executor.execute(tools);

    // FastTool may finish first, but results
    // must preserve the original input order.
    assert(results.size() == 2);
    assert(results[0].name == "SlowTool");
    assert(results[1].name == "FastTool");

    cout << "Test 3 PASSED: Result order\n\n";
}


// ==========================================
// Test 4: Empty tool collection
// ==========================================

void testEmptyTools() {

    ToolExecutor executor;

    auto results = executor.execute({});

    assert(results.empty());

    cout << "Test 4 PASSED: Empty tools\n\n";
}


// ==========================================
// Test 5: Verify actual concurrent execution
// ==========================================

void testActualConcurrency() {

    ToolExecutor executor;

    promise<void> startedA;
    promise<void> startedB;

    auto readyA = startedA.get_future();
    auto readyB = startedB.get_future();

    vector<Tool> tools = {
        {
            "ToolA",
            [&]() -> string {
                startedA.set_value();

                if (readyB.wait_for(seconds(2))
                    != future_status::ready) {
                    throw runtime_error(
                        "ToolB did not start concurrently"
                    );
                }

                return "A completed";
            }
        },
        {
            "ToolB",
            [&]() -> string {
                startedB.set_value();

                if (readyA.wait_for(seconds(2))
                    != future_status::ready) {
                    throw runtime_error(
                        "ToolA did not start concurrently"
                    );
                }

                return "B completed";
            }
        }
    };

    auto results = executor.execute(tools);

    assert(results.size() == 2);
    assert(results[0].success);
    assert(results[1].success);

    cout << "Test 5 PASSED: Actual concurrency\n\n";
}


// ==========================================
// Main
// ==========================================

int main() {

    testConcurrentExecution();
    testToolFailure();
    testResultOrder();
    testEmptyTools();
    testActualConcurrency();

    cout << "All tests passed!" << endl;

    return 0;
}

