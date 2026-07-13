# C++ Redis Clone

A high-performance, in-memory Key-Value store built from scratch in modern C++ (C++17). 

This project aims to closely mirror the architecture of the real Redis database by utilizing a **single-threaded, event-driven architecture** via Linux `epoll`. By bypassing user-space mutex lock contention entirely, the server achieves ultra-high throughput and seamlessly multiplexes thousands of concurrent clients.

## Key Features

- **In-Memory Storage**: $O(1)$ read and write performance using a combination of `std::unordered_map` and a doubly-linked `std::list`.
- **LRU Cache Eviction**: Automatically evicts the least recently used keys when memory capacity is reached, protecting against Out-Of-Memory (OOM) crashes.
- **Min-Heap TTL Expiration**: Support for Time-To-Live expiration using the `EX` syntax. The server runs an active expiration tick via a `std::vector` configured as a Min-Heap, guaranteeing memory leaks never occur.
- **Single-Threaded Epoll Loop**: Utilizes native POSIX sockets and `<sys/epoll.h>` to handle I/O multiplexing concurrently on a single CPU core.
- **AOF Persistence**: Logs mutating commands (`SET`, `DEL`) to a local `dump.aof` file asynchronously, relying on the Linux Kernel Page Cache for lock-free, zero-bottleneck durability.
- **Server-Side Pipelining**: Buffers responses and utilizes single, batched `write()` system calls to maximize network payload efficiency.

## Building the Project

Ensure you have `cmake` and `g++` installed.

```bash
mkdir build
cd build
cmake ..
make
```

## Running the Server

Start the server natively from the `build` directory:
```bash
./redis_clone
```
*The server binds to port 6379 and will automatically restore state from `dump.aof` if it exists.*

## Connecting as a Client

You can connect to the server using standard networking tools like `netcat` (nc):
```bash
nc localhost 6379
```

### Supported Commands

- `SET <key> <value> [EX seconds]`: Store a value, with an optional expiration time. 
  - *Example:* `SET mykey Hello World! EX 60`
- `GET <key>`: Retrieve a value.
- `DEL <key>`: Delete a key immediately.

## Benchmarking

A Python script is included to test throughput and client-side pipelining capabilities:
```bash
python3 benchmark.py
```
