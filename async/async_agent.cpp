#include <iostream>
#include <string>
#include <thread>
#include <future>
#include <chrono>
#include <mutex>
#include <iomanip>

using namespace std;
using namespace std::chrono;

mutex logMutex;
auto startTime = steady_clock::now();

void log(const string& msg) {
    lock_guard<mutex> lock(logMutex);

    double elapsed = duration<double>(
        steady_clock::now() - startTime
    ).count();

    cout << fixed << setprecision(2)
         << elapsed << "s  " << msg << endl;
}

// Simulate a remote tool invocation
string invokeTool(string name, int latency,
                  string result) {
    log("start " + name);

    this_thread::sleep_for(
        milliseconds(latency)
    );

    log("done  " + name);

    return result;
}

string getMetrics() {
    return invokeTool(
        "metrics", 400, "CPU utilization: 95%"
    );
}

string getDeployments() {
    return invokeTool(
        "deployments", 300, "New deployment detected"
    );
}

string getLogs() {
    return invokeTool(
        "logs", 200, "Database connection timeout"
    );
}

void analyze(string metrics,
             string deployments,
             string logs) {
    log("Analyzing collected results");

    log(metrics);
    log(deployments);
    log(logs);
}

void sequentialInvestigation() {
    log("Sequential investigation");

    auto metrics = getMetrics();
    auto deployments = getDeployments();
    auto logs = getLogs();

    analyze(metrics, deployments, logs);
}

void asyncInvestigation() {
    log("Asynchronous investigation");

    // Launch three independent asynchronous tasks
    future<string> f1 = async(
        launch::async, getMetrics
    );

    future<string> f2 = async(
        launch::async, getDeployments
    );

    future<string> f3 = async(
        launch::async, getLogs
    );

    // Main thread remains available
    while (true) {
        bool ready1 = f1.wait_for(milliseconds(0))
                      == future_status::ready;

        bool ready2 = f2.wait_for(milliseconds(0))
                      == future_status::ready;

        bool ready3 = f3.wait_for(milliseconds(0))
                      == future_status::ready;

        if (ready1 && ready2 && ready3)
            break;

        log("Agent is doing other work");

        this_thread::sleep_for(milliseconds(100));
    }

    // Retrieve results
    // Exceptions from tasks propagate through get()
    try {
        auto metrics = f1.get();
        auto deployments = f2.get();
        auto logs = f3.get();

        analyze(metrics, deployments, logs);

    } catch (const exception& e) {
        log(string("Tool failed: ") + e.what());
    }
}

int main() {
    sequentialInvestigation();

    cout << endl;

    asyncInvestigation();

    return 0;
}
