docker run --rm \
    --name storage-client \
    --network storage-net \
    -v "$PWD":/app \
    grpc-storage \
    ./build/storage_client
