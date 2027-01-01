# RPC Distributed Storage System Design

**Level 1 distributed systems lab — C++17, gRPC, Protocol Buffers, Docker**  
Interview preparation: Everpure / Moveworks

## 1. Problem statement

Build a small distributed key-value storage lab in which a C++ client sends remote procedure calls to independent storage servers. Each server runs in a separate Docker container and stores key-value pairs in memory.

The goal is to understand the mechanics of RPC before adding distributed storage algorithms.

### Functional requirements

- `Put(key, value)`: insert or overwrite a value on a selected node.
- `Get(key)`: retrieve a value or report that the key is not found.
- Support multiple independent storage nodes.
- Allow concurrent RPCs to different nodes.

### Learning requirements

- Request-response lifecycle, serialization, generated stubs and service implementation.
- Channel creation, Docker DNS, separate process and network namespaces.
- Thread safety, synchronous RPCs, and concurrent fan-out.
- Latency, deadlines, partial failures, retries and ambiguous write outcomes.

### Non-goals for this phase

No sharding, replication, consensus, distributed locks, durable storage, authentication or TLS. This is a local educational lab, not a production storage service.

## 2. Current progress

| Milestone | Status |
|---|---|
| Docker development image | Verified |
| C++ and gRPC dependencies | Verified |
| Protobuf code generation and CMake server build | Verified |
| Put/Get from client to server in one container | Verified |
| Client communicating with two separate storage containers | Verified |
| Concurrent writes to two nodes using `std::async` | Verified |
| Artificial latency and RPC deadlines | Next experiment; not verified |
| Retry, partitioning, replication and quorum | Future work |

Observed concurrent-client output:

```text
Node 1: SUCCESS
Node 2: SUCCESS
Total RPC time: 3 ms
```

This is one observed local-Docker run, not a performance benchmark. Both nodes run on the same physical Mac, so this setup simulates separate networked processes, not separate physical machines or independent hardware failure domains.

## 3. System architecture

```text
                      storage-client
               +--------------------------+
               | C++ StorageClient        |
               | Stub 1        Stub 2     |
               +----|-------------|-------+
                    |             |
                 Channel 1     Channel 2
                    |             |
         Docker network: storage-net (DNS)
                    |             |
      +-------------v---+   +-----v-----------+
      | storage-node-1  |   | storage-node-2  |
      | gRPC :50051     |   | gRPC :50051     |
      | StorageService  |   | StorageService  |
      | map + mutex     |   | map + mutex     |
      +-----------------+   +-----------------+
```

Each server owns its own process, memory, network endpoint, map and mutex. The same key can have different values on different nodes; no synchronization between nodes exists yet.

Both servers can listen on port 50051 because Docker gives them separate network namespaces. On the user-defined Docker network, the client connects using container DNS names:

- `storage-node-1:50051`
- `storage-node-2:50051`

`localhost:50051` inside the client container refers to that client container itself, not either server. Host port publishing is unnecessary for container-to-container traffic on this network.

## 4. RPC fundamentals

RPC (Remote Procedure Call) lets a program invoke a function in another process using an interface resembling a local call. Unlike local calls, RPCs can encounter network failures, server crashes, variable latency and ambiguous execution outcomes.

```text
Client code
  -> generated client stub
  -> serialize request (Protobuf)
  -> send over network (gRPC / HTTP/2 / TCP)
  -> deserialize on server
  -> generated service dispatch
  -> execute application handler
  -> serialize response and send
  -> deserialize on client
  -> return RPC status and response
```

Serialization converts structured data into bytes; deserialization reconstructs it. Raw C++ pointers are not useful across independent process address spaces.

| Component | Responsibility |
|---|---|
| Protocol Buffers | Message schema, generated message classes and binary serialization |
| gRPC | RPC transport, dispatch, statuses, deadlines and streaming |
| Channel | Reusable logical connection to an endpoint |
| Client stub | Generated client-side proxy that exposes RPC methods |
| ClientContext | Per-call configuration and state, including deadline |
| ServerContext | Per-call server-side metadata and cancellation information |
| Service implementation | Business logic, storage and synchronization |

The current lab uses unary RPCs (one request, one response). gRPC also supports server streaming, client streaming and bidirectional streaming.

## 5. Project layout

```text
grpc_storage/
├── Dockerfile
├── CMakeLists.txt
├── proto/
│   └── storage.proto
├── src/
│   ├── server.cpp
│   └── client.cpp
├── generated/                  # generated by protoc
│   ├── storage.pb.h
│   ├── storage.pb.cc
│   ├── storage.grpc.pb.h
│   └── storage.grpc.pb.cc
└── build/                      # generated Linux build artifacts
```

The examples below reconstruct the working baseline from our conversation. They are not a new inspection of the user's local repository. Build artifacts should not be committed; decide whether to check in generated sources or regenerate them during the build.

## 6. RPC contract — proto/storage.proto

```protobuf
syntax = "proto3";
package storage;

service StorageService {
    rpc Put(PutRequest) returns (PutResponse);
    rpc Get(GetRequest) returns (GetResponse);
}

message PutRequest {
    string key = 1;
    bytes value = 2;
}

message PutResponse {
    bool success = 1;
}

message GetRequest {
    string key = 1;
}

message GetResponse {
    bool found = 1;
    bytes value = 2;
}
```

Field numbers identify fields in the serialized format; they are not C++ array indexes. The `bytes` value supports arbitrary binary data. Preserve field numbers when evolving compatible schemas. A successful transport status is separate from an application result such as `found = false`.

## 7. Storage server — src/server.cpp

```cpp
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
    std::unordered_map<std::string, std::string> store;
    std::mutex mtx;

public:
    grpc::Status Put(grpc::ServerContext*,
                     const storage::PutRequest* request,
                     storage::PutResponse* response) override {
        std::lock_guard<std::mutex> lock(mtx);
        store[request->key()] = request->value();
        response->set_success(true);
        std::cout << "PUT: " << request->key() << std::endl;
        return grpc::Status::OK;
    }

    grpc::Status Get(grpc::ServerContext*,
                     const storage::GetRequest* request,
                     storage::GetResponse* response) override {
        std::lock_guard<std::mutex> lock(mtx);
        auto it = store.find(request->key());
        response->set_found(it != store.end());
        if (it != store.end())
            response->set_value(it->second);
        std::cout << "GET: " << request->key() << std::endl;
        return grpc::Status::OK;
    }
};

int main() {
    const std::string address = "0.0.0.0:50051";
    StorageServiceImpl service;
    grpc::ServerBuilder builder;
    builder.AddListeningPort(address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    std::unique_ptr<grpc::Server> server = builder.BuildAndStart();
    if (!server) {
        std::cerr << "Failed to start server\n";
        return 1;
    }
    std::cout << "Storage server listening on " << address << std::endl;
    server->Wait();
}
```

The synchronous gRPC server manages worker threads and can execute multiple handlers simultaneously. The mutex protects access to the shared map within a single node. `lock_guard` acquires the mutex on construction and releases it when leaving the scope (RAII).

There is no distributed lock here: independent maps do not share a critical section. A future replication protocol must address cross-node consistency separately. Never hold a local mutex across a potentially slow remote call without a carefully justified design.

## 8. Client — src/client.cpp

This reference combines the original single-node verification mode with the successful concurrent multi-node experiment. Two command-line arguments select both nodes; one selects a single node. This small CLI consolidation is a proposed convenience rather than a separately tested revision.

```cpp
#include <iostream>
#include <string>
#include <memory>
#include <future>
#include <chrono>
#include <grpcpp/grpcpp.h>
#include "storage.grpc.pb.h"

class StorageClient {
private:
    std::unique_ptr<storage::StorageService::Stub> stub;

public:
    explicit StorageClient(std::shared_ptr<grpc::Channel> channel)
        : stub(storage::StorageService::NewStub(channel)) {}

    bool Put(const std::string& key, const std::string& value) {
        storage::PutRequest request;
        request.set_key(key);
        request.set_value(value);

        storage::PutResponse response;
        grpc::ClientContext context;
        grpc::Status status = stub->Put(&context, request, &response);

        if (!status.ok()) {
            std::cerr << "PUT RPC failed: "
                      << status.error_code() << ": "
                      << status.error_message() << '\n';
            return false;
        }
        return response.success();
    }

    bool Get(const std::string& key, std::string& value) {
        storage::GetRequest request;
        request.set_key(key);

        storage::GetResponse response;
        grpc::ClientContext context;
        grpc::Status status = stub->Get(&context, request, &response);

        if (!status.ok()) {
            std::cerr << "GET RPC failed: "
                      << status.error_code() << ": "
                      << status.error_message() << '\n';
            return false;
        }
        if (!response.found()) return false;
        value = response.value();
        return true;
    }
};

int main(int argc, char* argv[]) {
    if (argc > 3) {
        std::cerr << "Usage: storage_client [node1:port [node2:port]]\n";
        return 1;
    }
    StorageClient node1(grpc::CreateChannel(
        argc > 1 ? argv[1] : "localhost:50051",
        grpc::InsecureChannelCredentials()));

    if (argc < 3) {
        std::string value;
        if (!node1.Put("block_001", "hello distributed systems")) return 1;
        std::cout << "PUT successful\n";
        if (!node1.Get("block_001", value)) return 1;
        std::cout << "GET successful: " << value << '\n';
        return 0;
    }

    StorageClient node2(grpc::CreateChannel(
        argv[2], grpc::InsecureChannelCredentials()));

    auto start = std::chrono::steady_clock::now();

    auto f1 = std::async(std::launch::async, [&node1]() {
        return node1.Put("block_001", "hello");
    });
    auto f2 = std::async(std::launch::async, [&node2]() {
        return node2.Put("block_002", "world");
    });

    bool success1 = f1.get();
    bool success2 = f2.get();

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    std::cout << "Node 1: " << (success1 ? "SUCCESS" : "FAILED") << '\n';
    std::cout << "Node 2: " << (success2 ? "SUCCESS" : "FAILED") << '\n';
    std::cout << "Total RPC time: " << elapsed << " ms\n";
    return (success1 && success2) ? 0 : 1;
}
```

`stub->Put()` is a synchronous unary RPC. `std::async(std::launch::async, ...)` executes each blocking call independently; `future.get()` joins the results. It is not gRPC's native asynchronous API.

The baseline `bool Get()` conflates RPC failure and missing key; a stronger client result should preserve the `grpc::Status`, the found flag and the data separately. For writes, a false return similarly does not establish that no write occurred.

## 9. Build environment and commands

The observed development container used GCC 13.3.0, CMake 3.28.3, protoc 3.21.12 and gRPC++ 1.51.1 on Ubuntu 24.04.

### Dockerfile (development image)

```dockerfile
FROM ubuntu:24.04

RUN apt-get update && apt-get install -y \
    g++ cmake make pkg-config \
    libgrpc++-dev libprotobuf-dev \
    protobuf-compiler protobuf-compiler-grpc \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
EXPOSE 50051
CMD ["/bin/bash"]
```

The development image contains build tools, not application binaries. Mount the project from the Mac for editing and compilation.

```bash
docker build -t grpc-storage .
docker run --rm -it --name storage-dev -v "$PWD":/app grpc-storage
```

Inside the development container:

```bash
g++ --version
cmake --version
protoc --version
pkg-config --modversion grpc++

mkdir -p generated
protoc -I proto \
    --cpp_out=generated \
    --grpc_out=generated \
    --plugin=protoc-gen-grpc="$(command -v grpc_cpp_plugin)" \
    proto/storage.proto
```

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.16)
project(grpc_storage LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
pkg_check_modules(GRPC REQUIRED IMPORTED_TARGET grpc++)
pkg_check_modules(PROTOBUF REQUIRED IMPORTED_TARGET protobuf)

foreach(target storage_server storage_client)
    if(target STREQUAL "storage_server")
        set(source src/server.cpp)
    else()
        set(source src/client.cpp)
    endif()
    add_executable(${target}
        ${source}
        generated/storage.pb.cc
        generated/storage.grpc.pb.cc)
    target_include_directories(${target} PRIVATE generated)
    target_link_libraries(${target} PRIVATE
        PkgConfig::GRPC PkgConfig::PROTOBUF Threads::Threads)
endforeach()
```

This consolidates the two originally verified CMake targets and explicitly links the thread library. The generated source files must exist before configuring. Run inside Docker:

```bash
cmake -S . -B build
cmake --build build -j2
```

Or rebuild from the Mac using a temporary container:

```bash
docker run --rm -v "$PWD":/app grpc-storage cmake --build build -j2
```

The build directory holds Linux binaries; do not execute them directly on macOS. Avoid reusing a macOS CMake build directory for the Linux build.

## 10. Deploy two nodes and test RPC

From the Mac project directory, create a network if it does not already exist:

```bash
docker network create storage-net
```

Start nodes (skip existing containers or remove them deliberately first):

```bash
docker run -d --name storage-node-1 --network storage-net \
    -v "$PWD":/app grpc-storage ./build/storage_server

docker run -d --name storage-node-2 --network storage-net \
    -v "$PWD":/app grpc-storage ./build/storage_server

docker ps
docker logs storage-node-1
docker logs storage-node-2
```

Single-node tests (each writes and then reads its own key):

```bash
docker run --rm --network storage-net -v "$PWD":/app \
    grpc-storage ./build/storage_client storage-node-1:50051

docker run --rm --network storage-net -v "$PWD":/app \
    grpc-storage ./build/storage_client storage-node-2:50051
```

Concurrent two-node test using the consolidated CLI in section 8:

```bash
docker run --rm --name storage-client --network storage-net \
    -v "$PWD":/app grpc-storage ./build/storage_client \
    storage-node-1:50051 storage-node-2:50051
```

If using the earlier hard-coded two-channel main instead, omit the two address arguments.

### Test matrix

| Test | Expected outcome |
|---|---|
| Put then Get on same node | Same value returned |
| Get a never-written key on healthy node | RPC OK, found=false |
| Put key on node 1, Get that unique key on node 2 | Not found (no replication) |
| Put same key with distinct values on each node | Independent values |
| Concurrent writes to both nodes | Both succeed when healthy |
| Stop node 2 | Node 1 can still succeed; node 2 RPC fails or times out |
| Restart a node | Its in-memory data is lost |

Use unique keys or fresh nodes for isolation tests. Two successful single-node Put/Get executions do not themselves prove isolation because each writes its own copy.

## 11. Next experiment — deadlines and partial failures

### Simulate a slow storage node

Add `<thread>`, `<chrono>` and `<cstdlib>` to the server. Add a delay member and constructor to the service:

```cpp
private:
    int delayMs;

public:
    explicit StorageServiceImpl(int delay) : delayMs(delay) {}
```

At the beginning of Put, before acquiring the mutex:

```cpp
std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
```

Replace the service construction in main:

```cpp
const char* env = std::getenv("DELAY_MS");
int delayMs = env ? std::stoi(env) : 0;
StorageServiceImpl service(delayMs);
```

Use valid nonnegative integer values for DELAY_MS in this lab. Remove both running containers before rebuilding their mounted server executable (this discards their in-memory values), then recreate them with `-e DELAY_MS=100` and `-e DELAY_MS=2000` respectively.

### Add a per-call deadline

In both client methods, after constructing the context and before invoking the stub:

```cpp
grpc::ClientContext context;
context.set_deadline(std::chrono::system_clock::now() +
                     std::chrono::milliseconds(500));
```

Expected illustrative outcomes:

| Experiment | Node 1 (100 ms) | Node 2 (2000 ms) | Fan-out wait |
|---|---|---|---|
| Concurrent, no deadline | OK | OK | About 2000 ms |
| Concurrent, 500 ms deadline | OK | DEADLINE_EXCEEDED | About 500 ms |
| Node 2 stopped | OK | Usually UNAVAILABLE (or deadline) | Bounded by deadline |

These are predictions, not observed lab results. Actual timing and status depend on scheduling, channel state and network conditions. A slow server handler is being simulated here, not physical network latency.

**Critical insight:** a client deadline is not a proof that the server did not execute the operation. The server may still finish its write even though the client returns DEADLINE_EXCEEDED. Check the key after the slow handler has had time to finish; use a unique key to distinguish this write from prior state.

To test partial failures after adding deadlines:

```bash
docker stop storage-node-2
# Run the two-node client again.
docker start storage-node-2
# Run again; values from before the stop are not durable.
```

### Retry design (future)

- Preserve distinct RPC statuses (UNAVAILABLE, DEADLINE_EXCEEDED, etc.).
- Retry only eligible transient failures, under an overall deadline.
- Use bounded exponential backoff with jitter.
- A simple overwrite with the same key/value is idempotent in isolation, but concurrent intervening writes can change its ordering semantics.
- Use request IDs, deduplication and version/conditional-write semantics when stronger guarantees are needed.
- Do not claim exactly-once execution based on TCP delivery or client retries.

## 12. Common debugging issues

| Symptom | Cause / fix |
|---|---|
| CMake cannot find /app/CMakeLists.txt | Build context lacks project files; use development image or add files first |
| vi: command not found | Minimal Ubuntu image; edit on Mac via bind mount or install vim |
| std::async is not a member of std | Include the standard header `<future>` |
| Connection refused on 127.0.0.1:50051 | Client points at itself; pass container DNS address and rebuild if needed |
| Both nodes listen on 50051 | Expected: separate network namespaces |
| New code appears not to run | Rebuild the mounted executable; restart running server when server code changes |
| Client waits indefinitely | Configure deadlines; current baseline has none |

## 13. Evolution toward a real storage system

| Phase | Design change | Concepts |
|---|---|---|
| 1 | Single-node unary RPC | Request-response, serialization |
| 2 | Independent multi-node servers | Endpoints, service discovery, isolation |
| 3 | Concurrent fan-out | Threads, futures, tail latency |
| 4 | Delays and failure injection | Deadlines, partial failure, ambiguous results |
| 5 | Bounded retry and deduplication | Idempotency, backoff, overload protection |
| 6 | Key routing / partition ownership | Sharding, hashing, consistent hashing |
| 7 | Replicate a value across nodes | Replication, ordering, consistency |
| 8 | Majority reads/writes and failover | Quorum, stale reads, failure models |
| 9 | Disk persistence | WAL, crash recovery, durability |
| 10 | Test and observe under load | Throughput, p50/p99, tracing, fault injection |

A production design requires explicit semantics for writes, membership changes, conflict resolution, durability, consistency, resource management, authentication and observability. A majority quorum by itself is not a complete consensus or linearizability protocol. In particular, a two-node system cannot sustain a one-node failure while still obtaining a strict majority of two.

## 14. Interview review questions

1. What happens between a client calling a stub and receiving the response?
2. Why is a remote call fundamentally different from a local call?
3. Why use Protocol Buffers, and how do client/server code stay compatible?
4. What are the lifetimes of a channel, stub and context?
5. Why does a synchronous gRPC server still require a mutex?
6. Why does a local mutex not coordinate independent storage nodes?
7. Why do concurrent RPCs still wait for the slowest node when all responses are required?
8. Does DEADLINE_EXCEEDED guarantee that a write did not happen?
9. How would you safely retry an operation with an ambiguous outcome?
10. How would you evolve these independent nodes into a partitioned or replicated store?

**Key mental model:** RPC is the communication mechanism, not the distributed storage algorithm. It transfers requests and responses; correctness across nodes must be designed explicitly.
