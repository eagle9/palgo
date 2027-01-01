#include <iostream>
#include <string>
#include <unordered_map>
#include <mutex>
#include <memory>

#include <grpcpp/grpcpp.h>
#include "storage.grpc.pb.h"

class StorageServiceImpl final
    : public storage::StorageService::Service {

private:
    // In-memory key-value storage
    std::unordered_map<std::string, std::string> store;

    // Protect shared storage from concurrent RPC requests
    std::mutex mtx;

public:
    // Handle remote write requests
    grpc::Status Put(
        grpc::ServerContext* context,
        const storage::PutRequest* request,
        storage::PutResponse* response) override {

        std::lock_guard<std::mutex> lock(mtx);

        store[request->key()] = request->value();

        response->set_success(true);

        std::cout << "PUT: " << request->key() << std::endl;

        return grpc::Status::OK;
    }

    // Handle remote read requests
    grpc::Status Get(
        grpc::ServerContext* context,
        const storage::GetRequest* request,
        storage::GetResponse* response) override {

        std::lock_guard<std::mutex> lock(mtx);

        auto it = store.find(request->key());

        if (it == store.end()) {
            response->set_found(false);
        } else {
            response->set_found(true);
            response->set_value(it->second);
        }

        std::cout << "GET: " << request->key() << std::endl;

        return grpc::Status::OK;
    }
};

int main() {
    std::string address = "0.0.0.0:50051";

    StorageServiceImpl service;

    grpc::ServerBuilder builder;

    // Configure the server's network endpoint
    builder.AddListeningPort(
        address,
        grpc::InsecureServerCredentials()
    );

    // Register our implementation of StorageService
    builder.RegisterService(&service);

    // Construct and start the gRPC server
    std::unique_ptr<grpc::Server> server =
        builder.BuildAndStart();

    if (!server) {
        std::cerr << "Failed to start server\n";
        return 1;
    }

    std::cout << "Storage server listening on "
              << address << std::endl;

    // Block the main thread until server shutdown
    server->Wait();

    return 0;
}
