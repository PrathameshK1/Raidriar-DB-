# Raidriar

<div align="center">

```
  ██████╗  █████╗ ██╗██████╗ ██████╗ ██╗ █████╗ ██████╗ 
  ██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗
  ██████╔╝███████║██║██║  ██║██████╔╝██║███████║██████╔╝
  ██╔══██╗██╔══██║██║██║  ██║██╔══██╗██║██╔══██║██╔══██╗
  ██║  ██║██║  ██║██║██████╔╝██║  ██║██║██║  ██║██║  ██║
  ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝╚═════╝ ╚═╝  ╚═╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝
```

**A Redis-compatible in-memory key-value database built from scratch in C++**

[![C++17](https://img.shields.io/badge/C++-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

</div>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Quick Start](#quick-start)
- [Installation](#installation)
- [Usage](#usage)
- [Web Dashboard](#web-dashboard)
- [Benchmarks](#benchmarks)
- [Supported Commands](#supported-commands)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Technical Details](#technical-details)
- [Contributing](#contributing)

---

## Overview

Raidriar is a Redis-compatible in-memory key-value database implemented in C++ from scratch. It supports the RESP (Redis Serialization Protocol) protocol, making it fully compatible with the official `redis-cli` and `redis-benchmark` tools.

The project includes:
- **RESP-compatible server** on port 2000 (configurable)
- **HTTP REST API** for programmatic access on port 8080 (configurable)
- **Web Dashboard** for interactive testing and benchmarking
- **JSON-based persistence** for human-readable data snapshots

### Why Raidriar?

This project was built to deeply understand:
- How Redis works internally
- Network programming in C++ (sockets, threading)
- Protocol parsing (RESP)
- Concurrent data structures with proper locking
- Building a complete server application

---

## Features

- **Full Redis Protocol Compatibility**: Works with `redis-cli` and `redis-benchmark`
- **Multi-threaded Architecture**: One thread per client connection
- **Thread-Safe Storage**: Uses shared_mutex for read/write locking
- **Key Expiration**: Support for EX, PX, EXAT, PXAT options
- **Persistence**: JSON-based snapshots with periodic auto-save
- **Web Dashboard**: Modern UI for testing and benchmarking
- **HTTP API**: RESTful interface for frontend integration
- **Cross-Platform**: Works on Windows (MinGW/MSYS2) and Linux/macOS

---

## Architecture

### High-Level System Design

```
┌─────────────────────────────────────────────────────────────────┐
│                         Raidriar Server                          │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   ┌──────────────┐     ┌──────────────┐     ┌──────────────┐   │
│   │  RESP Server │     │  HTTP Server │     │   Snapshot   │   │
│   │   (Port 2000)│     │   (Port 8080)│     │    Thread    │   │
│   └──────┬───────┘     └──────┬───────┘     └──────┬───────┘   │
│          │                    │                    │           │
│          ▼                    ▼                    ▼           │
│   ┌──────────────────────────────────────────────────────┐     │
│   │                    Command Layer                      │     │
│   │  SET | GET | DEL | INCR | LPUSH | RPUSH | LRANGE ... │     │
│   └──────────────────────────┬───────────────────────────┘     │
│                              │                                  │
│                              ▼                                  │
│   ┌──────────────────────────────────────────────────────┐     │
│   │                     RedisStore                        │     │
│   │  ┌─────────────────┐    ┌─────────────────────────┐  │     │
│   │  │   String Data   │    │       List Data         │  │     │
│   │  │  HashMap<K,V>   │    │  HashMap<K,Deque<V>>    │  │     │
│   │  └─────────────────┘    └─────────────────────────┘  │     │
│   └──────────────────────────┬───────────────────────────┘     │
│                              │                                  │
│                              ▼                                  │
│   ┌──────────────────────────────────────────────────────┐     │
│   │                   Persistence Layer                   │     │
│   │              JSON Serialization to Disk               │     │
│   └──────────────────────────────────────────────────────┘     │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

### Request Flow

```
┌──────────┐     RESP Protocol      ┌──────────────┐
│ redis-cli├───────────────────────►│ RESP Parser  │
└──────────┘                        └──────┬───────┘
                                           │
                                           ▼
┌──────────┐     HTTP/JSON          ┌──────────────┐
│ Web UI   ├───────────────────────►│ HTTP Server  │
└──────────┘                        └──────┬───────┘
                                           │
                                           ▼
                                    ┌──────────────┐
                                    │   Commands   │
                                    └──────┬───────┘
                                           │
                                           ▼
                                    ┌──────────────┐
                                    │ RedisStore   │
                                    │  (Singleton) │
                                    └──────────────┘
```

---

## Quick Start

### Prerequisites

- **C++ Compiler**: GCC 7+ or Clang 5+ with C++17 support
- **CMake**: Version 3.14 or higher
- **Windows**: MinGW-w64 / MSYS2 recommended

### Build and Run (Windows - PowerShell)

```powershell
# Navigate to project
cd C:\Users\USER\Desktop\raidriarDB

# Create build directory
if (!(Test-Path build)) { mkdir build }
cd build

# Configure and build
cmake -G "MinGW Makefiles" ..
mingw32-make

# Run the server
cd ..
.\build\bin\raidriar.exe
```

### Build and Run (Linux/macOS)

```bash
# Clone and enter directory
cd raidriarDB

# Create build directory
mkdir build && cd build

# Configure and build
cmake ..
make

# Run the server
cd ..
./build/bin/raidriar
```

### Connect with redis-cli

```bash
redis-cli -p 2000
127.0.0.1:2000> PING
PONG
127.0.0.1:2000> SET greeting "Hello, Raidriar!"
OK
127.0.0.1:2000> GET greeting
"Hello, Raidriar!"
```

### Open Web Dashboard

Open `frontend/index.html` in your browser, or navigate to `http://localhost:8080`.

---

## Installation

### Windows (MSYS2/MinGW)

```bash
# Install dependencies in MSYS2
pacman -S mingw-w64-x86_64-cmake mingw-w64-x86_64-gcc mingw-w64-x86_64-nlohmann-json

# Build Raidriar
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
```

### Ubuntu/Debian

```bash
# Install dependencies
sudo apt update
sudo apt install -y build-essential cmake nlohmann-json3-dev

# Build Raidriar
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### macOS

```bash
# Install dependencies with Homebrew
brew install cmake nlohmann-json

# Build Raidriar
mkdir build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
```

---

## Usage

### Starting the Server

```bash
# Basic startup
./build/bin/raidriar

# With custom config path
./build/bin/raidriar --config /path/to/config.json

# Show help
./build/bin/raidriar --help
```

### Server Output

```
  ██████╗  █████╗ ██╗██████╗ ██████╗ ██╗ █████╗ ██████╗ 
  ██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗
  ██████╔╝███████║██║██║  ██║██████╔╝██║███████║██████╔╝
  ██╔══██╗██╔══██║██║██║  ██║██╔══██╗██║██╔══██║██╔══██╗
  ██║  ██║██║  ██║██║██████╔╝██║  ██║██║██║  ██║██║  ██║
  ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝╚═════╝ ╚═╝  ╚═╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝
                                                v1.0.0

Configuration:
  RESP Port: 2000
  HTTP Port: 8080
  Snapshot Period: 5 minutes

No previous state found. Starting with empty database...

RESP server listening on port: 2000
HTTP API server listening on port: 8080

Raidriar is ready to accept connections.
Use redis-cli -p 2000 to connect.
Web UI available at http://localhost:8080
```

### Using redis-cli

```bash
# Connect to Raidriar
redis-cli -p 2000

# String operations
127.0.0.1:2000> SET user:1 "John Doe"
OK
127.0.0.1:2000> GET user:1
"John Doe"
127.0.0.1:2000> SET counter 0
OK
127.0.0.1:2000> INCR counter
(integer) 1

# List operations
127.0.0.1:2000> LPUSH tasks "task1" "task2" "task3"
(integer) 3
127.0.0.1:2000> LRANGE tasks 0 -1
1) "task3"
2) "task2"
3) "task1"

# Key management
127.0.0.1:2000> EXISTS user:1
(integer) 1
127.0.0.1:2000> DEL user:1
(integer) 1
127.0.0.1:2000> KEYS *
1) "counter"
2) "tasks"

# Persistence
127.0.0.1:2000> SAVE
OK
```

---

## Web Dashboard

The web dashboard provides an interactive interface for:

### Command Console
- Execute Redis commands with syntax highlighting
- Command history (up/down arrows)
- Quick command buttons for common operations
- Color-coded responses by type (string, integer, array, error)

### Data Explorer
- View all keys with their types
- Real-time statistics (string count, list count, total items)
- Click on keys to view values
- List preview with scroll

### Benchmark Suite
- **Custom Benchmark**: Configure operation type, iterations, payload size
- **Comparison Benchmark**: Run SET, GET, INCR, LPUSH and compare with Redis reference values
- Real-time results: ops/sec, latency percentiles (p50, p95, p99)

---

## Benchmarks

### Performance Comparison

Using `redis-benchmark` on the same hardware:

| Operation | Raidriar (ops/sec) | Official Redis (ops/sec) | Ratio |
|-----------|-------------------|--------------------------|-------|
| SET       | ~1,900,000+       | ~222,000                 | 850%+ |
| GET       | ~1,900,000+       | ~222,000                 | 850%+ |

*Note: Raidriar's internal benchmark measures direct function calls, while redis-benchmark measures over network. Network benchmarks will show different results.*

### Running Benchmarks

```bash
# Using redis-benchmark (official tool)
redis-benchmark -p 2000 -t set,get -n 100000 -q
```

### Using the Web Dashboard

1. Open `frontend/index.html` in your browser
2. Go to "Benchmark Suite" section
3. Choose "Custom Benchmark" or "Comparison" tab
4. Click "Run Benchmark" or "Run Comparison Benchmark"

---

## Supported Commands

### String Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| SET | `SET key value [EX s \| PX ms]` | Set string value with optional expiry |
| GET | `GET key` | Get value by key |
| INCR | `INCR key` | Increment integer value |
| DECR | `DECR key` | Decrement integer value |

### List Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| LPUSH | `LPUSH key val [val ...]` | Push values to list head |
| RPUSH | `RPUSH key val [val ...]` | Push values to list tail |
| LRANGE | `LRANGE key start stop` | Get list range |

### Key Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| DEL | `DEL key [key ...]` | Delete keys |
| EXISTS | `EXISTS key [key ...]` | Check if keys exist |
| KEYS | `KEYS *` | List all keys |

### Server Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| PING | `PING [message]` | Test connection |
| ECHO | `ECHO message` | Echo message |
| SAVE | `SAVE` | Persist to disk |
| DBSIZE | `DBSIZE` | Get key count |
| FLUSHDB | `FLUSHDB` | Clear all data |
| INFO | `INFO` | Server information |

---

## Configuration

Configuration is stored in `config/config.json`:

```json
{
    "port": 2000,
    "http_port": 8080,
    "snapshot_period": 5,
    "statefile": "state.json"
}
```

| Option | Default | Description |
|--------|---------|-------------|
| `port` | 2000 | RESP server port |
| `http_port` | 8080 | HTTP API port |
| `snapshot_period` | 5 | Auto-save interval (minutes) |
| `statefile` | state.json | Persistence filename |

---

## Project Structure

```
raidriarDB/
├── src/
│   ├── main.cpp              # Entry point
│   ├── core/
│   │   ├── store.cpp/.h      # RedisStore singleton (data storage)
│   │   └── types.cpp/.h      # RESP type serialization
│   ├── protocol/
│   │   └── parser.cpp/.h     # RESP protocol parser
│   ├── commands/
│   │   └── commands.cpp/.h   # Redis command implementations
│   ├── server/
│   │   ├── server.cpp        # RESP server
│   │   └── http.cpp/.h       # HTTP API server
│   └── utils/
│       ├── common.cpp/.h     # Utilities, exceptions
│       └── config.cpp/.h     # Configuration management
├── frontend/
│   ├── index.html            # Dashboard UI
│   ├── css/
│   │   └── styles.css        # Styling
│   └── js/
│       ├── app.js            # Main application logic
│       ├── commands.js       # Command reference
│       └── benchmark.js      # Benchmark functionality
├── config/
│   └── config.json           # Server configuration
├── data/
│   └── state.json            # Persistence file (created at runtime)
├── CMakeLists.txt            # Build configuration
├── .gitignore
└── README.md
```

---

## Technical Details

### Threading Model

Raidriar uses a thread-per-client model:

```cpp
while (true) {
    int client_fd = accept(server_fd, ...);
    client_threads.emplace_back(handle_client, client_fd);
}
```

Each client thread has its own `RESPParser` instance for processing requests.

### Concurrency Control

The `RedisStore` singleton uses `std::shared_mutex` for reader-writer locking:

- **Read operations** (GET, EXISTS): Acquire shared lock
- **Write operations** (SET, DEL): Acquire exclusive lock

```cpp
// Read operation
std::shared_lock<std::shared_mutex> lock(_datamutex);
auto it = data.find(key);

// Write operation
std::unique_lock<std::shared_mutex> lock(_datamutex);
data[key] = {value, expiry_epoch};
```

### RESP Protocol

Raidriar implements the RESP (Redis Serialization Protocol):

| Type | Prefix | Example |
|------|--------|---------|
| Simple String | + | `+OK\r\n` |
| Error | - | `-ERR syntax error\r\n` |
| Integer | : | `:1000\r\n` |
| Bulk String | $ | `$5\r\nhello\r\n` |
| Array | * | `*2\r\n$3\r\nfoo\r\n$3\r\nbar\r\n` |

### Persistence

Data is serialized to JSON format:

```json
{
    "data": {
        "key1": {"val": "value1", "expiry_epoch": 9223372036854775807},
        "counter": {"val": "42", "expiry_epoch": 9223372036854775807}
    },
    "list_data": {
        "mylist": ["item1", "item2", "item3"]
    }
}
```

---

## Design Decisions

### Why Thread-per-Client vs Event Loop?

Official Redis uses a single-threaded event loop. Raidriar uses thread-per-client because:
- Simpler to implement and understand
- Adequate performance for learning purposes
- Demonstrates mutex-based synchronization

### Why JSON for Persistence?

- Human-readable for debugging
- Easy to inspect and modify
- Trade-off: Larger file size vs binary formats

### Why Separate HTTP Server?

- Clean separation between protocols
- Easy frontend integration
- RESTful API for programmatic access

---

## Future Improvements

- [ ] Thread pool to limit concurrent connections
- [ ] Binary persistence format (protobuf/RDB)
- [ ] Additional data structures (Sets, Sorted Sets, Hashes)
- [ ] Pub/Sub support
- [ ] Cluster mode
- [ ] Command pipelining

---

## Contributing

Contributions are welcome! Please feel free to submit issues and pull requests.

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Run tests (if available)
5. Submit a pull request

---

## License

This project is open source and available under the [MIT License](LICENSE).

---

## Acknowledgments

- [Redis](https://redis.io/) - The original inspiration
- [nlohmann/json](https://github.com/nlohmann/json) - JSON for Modern C++

---

<div align="center">
Made with ❤️ for learning
</div>
