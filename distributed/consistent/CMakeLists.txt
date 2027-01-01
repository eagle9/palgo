cmake_minimum_required(VERSION 3.16)

project(grpc_storage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GRPC REQUIRED IMPORTED_TARGET grpc++)
pkg_check_modules(PROTOBUF REQUIRED IMPORTED_TARGET protobuf)

add_executable(storage_server
    src/server.cpp
    generated/storage.pb.cc
    generated/storage.grpc.pb.cc
)

target_include_directories(storage_server PRIVATE generated)

target_link_libraries(storage_server PRIVATE
    PkgConfig::GRPC
    PkgConfig::PROTOBUF
)
add_executable(storage_client
    src/client.cpp
    generated/storage.pb.cc
    generated/storage.grpc.pb.cc
)

target_include_directories(storage_client PRIVATE generated)

target_link_libraries(storage_client PRIVATE
    PkgConfig::GRPC
    PkgConfig::PROTOBUF
)
