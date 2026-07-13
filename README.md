# C++ Redis Clone

A high-performance, in-memory Key-Value store built from scratch in modern C++ (C++17). This project implements a custom LRU (Least Recently Used) cache, an Append-Only File (AOF) persistence layer, and a multithreaded POSIX TCP server capable of handling multiple concurrent client connections.

## Features

- **In-Memory Storage**: $O(1)$ read and write performance using a combination of `std::unordered_map` and `std::list`.
- **LRU Cache Eviction**: Automatically evicts the least recently used keys when the memory capacity is reached to prevent out-of-memory crashes.
- **AOF Persistence**: Logs every mutating command (`SET`, `DEL`) to a local `dump.aof` file and instantly flushes to disk. Replays history on server startup to reconstruct state.
- **Multithreaded TCP Server**: Utilizes native POSIX sockets (`sys/socket.h`) and a pre-allocated C++ Thread Pool (`std::thread`, `std::condition_variable`) to handle thousands of concurrent client connections without blocking.
- **Case-Insensitive Command Parser**: Robust parser that handles malformed inputs and space-separated values cleanly.
- **Containerized**: Includes a multi-stage Dockerfile for secure, minimal deployments.

## Architecture

1. **LRUCache**: The core data structure protected by a `std::shared_mutex`.
2. **AOFManager**: The disk I/O layer that manages the append-only file.
3. **CommandParser**: The engine that safely translates raw byte strings from the network into actionable commands.
4. **ThreadPool**: A synchronized worker pool that minimizes thread allocation overhead.
5. **TCPServer**: The network layer that listens for clients and dispatches their sockets to the worker pool.

## Building the Project

Ensure you have `cmake` and `g++` installed.

```bash
mkdir build
cd build
cmake ..
make
```

## Running the Server

Start the server natively:
```bash
./redis_clone
```
*The server will automatically attempt to load data from `dump.aof` if it exists, and will bind to port 6379.*

## Connecting as a Client

Open a new terminal and connect using `netcat`:
```bash
nc localhost 6379
```

Supported Commands:
- `SET <key> <value>`: Store a value. (e.g., `SET username oprah`)
- `GET <key>`: Retrieve a value. (e.g., `GET username`)
- `DEL <key>`: Delete a key. (e.g., `DEL username`)

## Benchmarking

A Python benchmarking script is included to measure the server's throughput across multiple concurrent threads.
```bash
python3 benchmark.py
```
