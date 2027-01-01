terraform {
  required_providers {
    docker = {
      source  = "kreuzwerker/docker"
      version = "~> 3.0"
    }
  }
}

provider "docker" {}

resource "docker_container" "storage_node" {
  count = 2

  name        = "storage-node-${count.index + 1}"
  image       = "grpc-storage:latest"
  working_dir = "/app"
  command     = ["./build/storage_server"]

  volumes {
    host_path      = abspath(path.module)
    container_path = "/app"
  }

  networks_advanced {
    name = "storage-net"
  }
}

output "storage_endpoints" {
  value = [for node in docker_container.storage_node : "${node.name}:50051"]
}
