#include <future>
#include <iostream>
#include <string>
#include <memory>

#include <grpcpp/grpcpp.h>
#include "storage.grpc.pb.h"

class StorageClient {
private:
    // Generated client-side RPC interface
    std::unique_ptr<storage::StorageService::Stub> stub;

public:
    explicit StorageClient(
        std::shared_ptr<grpc::Channel> channel)
        : stub(storage::StorageService::NewStub(channel)) {}

    bool Put(const std::string& key,
             const std::string& value) {

        // Construct the request message
        storage::PutRequest request;
        request.set_key(key);
        request.set_value(value);

        // Response populated by gRPC
        storage::PutResponse response;

        // Context for this individual RPC
        grpc::ClientContext context;

        // Make the synchronous remote procedure call
        grpc::Status status =
            stub->Put(&context, request, &response);

        if (!status.ok()) {
            std::cerr << "RPC failed: "
                      << status.error_message() << std::endl;
            return false;
        }

        return response.success();
    }

    bool Get(const std::string& key, std::string& value) {

        storage::GetRequest request;
        request.set_key(key);

        storage::GetResponse response;
        grpc::ClientContext context;

        // Make the synchronous remote procedure call
        grpc::Status status =
            stub->Get(&context, request, &response);

        if (!status.ok()) {
            std::cerr << "RPC failed: "
                      << status.error_message() << std::endl;
            return false;
        }

        if (!response.found()) {
            return false;
        }

        value = response.value();
        return true;
    }
};

int main() {

    StorageClient node1(grpc::CreateChannel(
        "storage-node-1:50051",
        grpc::InsecureChannelCredentials()
    ));

    StorageClient node2(grpc::CreateChannel(
        "storage-node-2:50051",
        grpc::InsecureChannelCredentials()
    ));

    auto start = std::chrono::steady_clock::now();

    // Launch RPC to node 1 in a separate thread
    auto f1 = std::async(std::launch::async, [&node1]() {
        return node1.Put("block_001", "hello");
    });

    // Launch RPC to node 2 in another thread
    auto f2 = std::async(std::launch::async, [&node2]() {
        return node2.Put("block_002", "world");
    });

    // Wait for both RPC results
    bool success1 = f1.get();
    bool success2 = f2.get();

    auto end = std::chrono::steady_clock::now();

    auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            end - start
        ).count();

    std::cout << "Node 1: "
              << (success1 ? "SUCCESS" : "FAILED") << "\n";

    std::cout << "Node 2: "
              << (success2 ? "SUCCESS" : "FAILED") << "\n";

    std::cout << "Total RPC time: "
              << elapsed << " ms\n";

    return (success1 && success2) ? 0 : 1;
}
