/*
 * 01_partial_failure.cpp
 *
 * Distributed Systems Training:
 * Simulate partial failures in a replicated storage system.
 *
 * Three replicas receive concurrent write requests.
 * A write succeeds when a majority acknowledges it.
 *
 * This is a simulation using threads, not real network RPC.
clang++ -std=c++17 -Wall -Wextra -pthread \
    01_partial_failure.cpp
 */

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <thread>
#include <future>
#include <mutex>
#include <chrono>
#include <stdexcept>
#include <cassert>
#include <memory>

// Different failure scenarios for a storage node.
enum class FailureMode {
    NONE,
    CRASH,
    REQUEST_LOST,
    RESPONSE_LOST
};

class StorageNode {
private:
    // Unique identifier of this storage node.
    std::string name;

    // Simulated local storage.
    std::unordered_map<std::string, int> data;

    // Protects concurrent access to local storage.
    mutable std::mutex mtx;

    // Simulated failure behavior.
    FailureMode failureMode;

    // Simulated network and processing latency.
    int latencyMs;

public:
    StorageNode(
        std::string nodeName,
        FailureMode mode = FailureMode::NONE,
        int latency = 100
    )
        : name(nodeName),
          failureMode(mode),
          latencyMs(latency) {}

    const std::string& getName() const {
        return name;
    }

    bool write(const std::string& key, int value) {

        // Simulate network and processing latency.
        std::this_thread::sleep_for(
            std::chrono::milliseconds(latencyMs)
        );

        // The server is unavailable.
        if (failureMode == FailureMode::CRASH) {
            throw std::runtime_error(
                name + ": node crashed"
            );
        }

        // The request never reaches the server.
        if (failureMode == FailureMode::REQUEST_LOST) {
            throw std::runtime_error(
                name + ": request lost"
            );
        }

        // Execute the write on local storage.
        {
            std::lock_guard<std::mutex> lock(mtx);
            data[key] = value;
        }

        // The write succeeded, but the client
        // never received its acknowledgment.
        if (failureMode == FailureMode::RESPONSE_LOST) {
            throw std::runtime_error(
                name + ": response lost"
            );
        }

        return true;
    }

    // Inspect local storage for testing purposes.
    int read(const std::string& key) const {
        std::lock_guard<std::mutex> lock(mtx);
        return data.at(key);
    }

    bool contains(const std::string& key) const {
        std::lock_guard<std::mutex> lock(mtx);
        return data.find(key) != data.end();
    }
};

class DistributedStorage {
private:
    // Independent storage replicas.
    std::vector<std::shared_ptr<StorageNode>> nodes;

    // Minimum acknowledgments required for success.
    std::size_t quorum;

public:
    explicit DistributedStorage(
        std::vector<std::shared_ptr<StorageNode>> replicas
    )
        : nodes(std::move(replicas)),
          quorum(nodes.size() / 2 + 1) {

        if (nodes.empty()) {
            throw std::invalid_argument("No replicas");
        }
    }

    bool write(const std::string& key, int value) {

        // Each future represents the result of
        // an independent remote write operation.
        std::vector<std::future<bool>> futures;

        // Step 1: Send requests concurrently.
        for (const auto& node : nodes) {

            futures.push_back(
                std::async(
                    std::launch::async,
                    [node, key, value]() {
                        return node->write(key, value);
                    }
                )
            );
        }

        // Step 2: Collect acknowledgments.
        std::size_t successCount = 0;

        for (std::size_t i = 0; i < futures.size(); ++i) {

            try {
                if (futures[i].get()) {
                    ++successCount;

                    std::cout
                        << nodes[i]->getName()
                        << ": ACK\n";
                }
            }
            catch (const std::exception& e) {

                // A single node failure does not
                // terminate the entire operation.
                std::cout
                    << "Failure: "
                    << e.what()
                    << '\n';
            }
        }

        // Step 3: Determine whether quorum was reached.
        std::cout
            << "Acknowledgments: "
            << successCount
            << "/" << nodes.size()
            << ", quorum: " << quorum
            << '\n';

        return successCount >= quorum;
    }
};
using Mode = FailureMode;

// Helper function to construct storage nodes.
std::shared_ptr<StorageNode> makeNode(
    const std::string& name,
    Mode mode = Mode::NONE,
    int latency = 100
) {
    return std::make_shared<StorageNode>(
        name, mode, latency
    );
}

// Test 1: All replicas are healthy.
void testAllHealthy() {
    std::cout << "\nTest 1: All healthy\n";

    auto a = makeNode("A");
    auto b = makeNode("B");
    auto c = makeNode("C");

    DistributedStorage storage({a, b, c});

    assert(storage.write("x", 100));

    assert(a->read("x") == 100);
    assert(b->read("x") == 100);
    assert(c->read("x") == 100);

    std::cout << "PASSED\n";
}

// Test 2: One replica crashes.
// The remaining two replicas form a quorum.
void testOneCrash() {
    std::cout << "\nTest 2: One node crashes\n";

    auto a = makeNode("A");
    auto b = makeNode("B");
    auto c = makeNode("C", Mode::CRASH);

    DistributedStorage storage({a, b, c});

    assert(storage.write("x", 100));

    assert(a->read("x") == 100);
    assert(b->read("x") == 100);
    assert(!c->contains("x"));

    std::cout << "PASSED\n";
}

// Test 3: Two replicas crash.
// The system cannot achieve a quorum.
void testTwoCrashes() {
    std::cout << "\nTest 3: Two nodes crash\n";

    auto a = makeNode("A");
    auto b = makeNode("B", Mode::CRASH);
    auto c = makeNode("C", Mode::CRASH);

    DistributedStorage storage({a, b, c});

    assert(!storage.write("x", 100));

    // The failed quorum does not mean
    // that no replica executed the write.
    assert(a->read("x") == 100);

    std::cout << "PASSED\n";
}

// Test 4: A request is lost.
void testRequestLost() {
    std::cout << "\nTest 4: Request lost\n";

    auto a = makeNode("A");
    auto b = makeNode("B");
    auto c = makeNode("C", Mode::REQUEST_LOST);

    DistributedStorage storage({a, b, c});

    assert(storage.write("x", 100));

    // C never executed the request.
    assert(!c->contains("x"));

    std::cout << "PASSED\n";
}

// Test 5: A response is lost.
void testResponseLost() {
    std::cout << "\nTest 5: Response lost\n";

    auto a = makeNode("A");
    auto b = makeNode("B");
    auto c = makeNode("C", Mode::RESPONSE_LOST);

    DistributedStorage storage({a, b, c});

    assert(storage.write("x", 100));

    // C executed the write successfully,
    // even though the client received no ACK.
    assert(c->read("x") == 100);

    std::cout << "PASSED\n";
}

// Test 6: Quorum failure with successful writes.
void testAmbiguousFailure() {
    std::cout << "\nTest 6: Ambiguous failure\n";

    auto a = makeNode("A");
    auto b = makeNode("B", Mode::RESPONSE_LOST);
    auto c = makeNode("C", Mode::RESPONSE_LOST);

    DistributedStorage storage({a, b, c});

    // The client received only one ACK.
    assert(!storage.write("x", 100));

    // However, ALL THREE replicas executed the write.
    assert(a->read("x") == 100);
    assert(b->read("x") == 100);
    assert(c->read("x") == 100);

    std::cout << "PASSED\n";
}

int main() {
    testAllHealthy();
    testOneCrash();
    testTwoCrashes();
    testRequestLost();
    testResponseLost();
    testAmbiguousFailure();

    std::cout << "\nAll tests passed!\n";

    return 0;
}
