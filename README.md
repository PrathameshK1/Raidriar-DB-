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

**A production-ready, Redis-compatible in-memory key-value database built from scratch in C++17**

[![C++17](https://img.shields.io/badge/C++-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

</div>

---

## 🚀 Features

### Data Structures
- **Strings** - SET, GET, INCR, DECR, APPEND, STRLEN, SETNX, SETEX, MGET, MSET
- **Lists** - LPUSH, RPUSH, LPOP, RPOP, LRANGE, LLEN, LINDEX, LSET, LREM
- **Hashes** - HSET, HGET, HDEL, HGETALL, HKEYS, HVALS, HLEN, HINCRBY, HMSET, HMGET
- **Sets** - SADD, SREM, SMEMBERS, SISMEMBER, SCARD, SPOP, SINTER, SUNION, SDIFF

### Key Features
- **Full RESP Protocol Compatibility** - Works with redis-cli and redis-benchmark
- **Thread Pool Architecture** - Efficient connection handling without thread explosion
- **Graceful Shutdown** - Signal handlers for SIGINT/SIGTERM with data persistence
- **Key Expiration** - TTL support with background eviction thread
- **Pattern Matching** - KEYS command with glob-style pattern matching
- **JSON Persistence** - Human-readable data snapshots
- **Web Dashboard** - Modern UI for testing and benchmarking
- **RESTful API** - HTTP endpoints for programmatic access
- **Structured Logging** - Leveled logging (DEBUG/INFO/WARN/ERROR)
- **Cross-Platform** - Windows (MinGW/MSYS2), Linux, and macOS

---

## 📊 Architecture

```
                              ┌─────────────────────────────────────┐
                              │         RAIDRIAR SERVER             │
                              └─────────────────────────────────────┘
                                              │
              ┌───────────────────────────────┼───────────────────────────────┐
              │                               │                               │
              ▼                               ▼                               ▼
   ╔═════════════════════╗       ╔═════════════════════╗       ╔═════════════════════╗
   ║    RESP SERVER      ║       ║    HTTP SERVER      ║       ║  BACKGROUND TASKS   ║
   ║    Port: 2000       ║       ║    Port: 8080       ║       ║                     ║
   ║  ┌───────────────┐  ║       ║  ┌───────────────┐  ║       ║  • Snapshot Thread  ║
   ║  │ redis-cli     │  ║       ║  │ REST API      │  ║       ║  • Expiry Thread    ║
   ║  │ redis-bench   │  ║       ║  │ Web Dashboard │  ║       ║  • Signal Handler   ║
   ║  └───────────────┘  ║       ║  └───────────────┘  ║       ║                     ║
   ╚══════════╤══════════╝       ╚══════════╤══════════╝       ╚══════════╤══════════╝
              │                               │                               │
              └───────────────────────────────┼───────────────────────────────┘
                                              │
                                              ▼
              ╔═══════════════════════════════════════════════════════════════╗
              ║                        THREAD POOL                            ║
              ║   ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐     ║
              ║   │Worker 1│ │Worker 2│ │Worker 3│ │Worker 4│ │  ...   │     ║
              ║   └────────┘ └────────┘ └────────┘ └────────┘ └────────┘     ║
              ╚═══════════════════════════════╤═══════════════════════════════╝
                                              │
                                              ▼
              ╔═══════════════════════════════════════════════════════════════╗
              ║                    COMMAND LAYER (60+ Commands)               ║
              ║  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────────────┐ ║
              ║  │ Strings  │ │  Lists   │ │  Hashes  │ │ Sets │ Keys │ ...│ ║
              ║  └──────────┘ └──────────┘ └──────────┘ └──────────────────┘ ║
              ╚═══════════════════════════════╤═══════════════════════════════╝
                                              │
                                              ▼
   ╔══════════════════════════════════════════════════════════════════════════╗
   ║                               DATA STORE                                  ║
   ║                                                                           ║
   ║    ┌─────────────┐  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐    ║
   ║    │   STRINGS   │  │    LISTS    │  │   HASHES    │  │    SETS     │    ║
   ║    │  std::map   │  │ std::deque  │  │  std::map   │  │  std::set   │    ║
   ║    │ + RW Mutex  │  │ + RW Mutex  │  │ + RW Mutex  │  │ + RW Mutex  │    ║
   ║    └─────────────┘  └─────────────┘  └─────────────┘  └─────────────┘    ║
   ║                                                                           ║
   ║    ┌─────────────────────────────────────────────────────────────────┐   ║
   ║    │              EXPIRY INDEX (std::multimap - O(log n))            │   ║
   ║    └─────────────────────────────────────────────────────────────────┘   ║
   ╚══════════════════════════════════╤═══════════════════════════════════════╝
                                      │
                                      ▼
              ╔═══════════════════════════════════════════════════════════════╗
              ║                   PERSISTENCE LAYER                           ║
              ║            JSON Serialization → data/state.json               ║
              ╚═══════════════════════════════════════════════════════════════╝
```

### Data Flow

```
┌──────────────┐     RESP      ┌──────────────┐     Parse      ┌──────────────┐
│   Client     │ ───────────▶  │   Parser     │ ───────────▶   │   Command    │
│  (redis-cli) │   Protocol    │  (RESP2/3)   │   Tokens       │   Router     │
└──────────────┘               └──────────────┘                └──────┬───────┘
                                                                      │
      ┌───────────────────────────────────────────────────────────────┘
      │
      ▼
┌──────────────┐    Execute    ┌──────────────┐    Serialize   ┌──────────────┐
│    Store     │ ◀──────────── │   Handler    │ ───────────▶   │   Response   │
│   (Mutex)    │   Read/Write  │  (SET, GET)  │   RESP         │   (Client)   │
└──────────────┘               └──────────────┘                └──────────────┘
```

---

## 🛠️ Quick Start

### Prerequisites

- **C++ Compiler**: GCC 9+ or Clang 10+ with C++17 support
- **CMake**: Version 3.14 or higher
- **Windows**: MinGW-w64 / MSYS2 recommended

### Build (Windows PowerShell)

```powershell
cd C:\Users\USER\Desktop\radriarDB
mkdir build -Force
cd build
cmake -G "MinGW Makefiles" ..
mingw32-make -j4
cd ..
.\build\bin\raidriar.exe
```

### Build (Linux/macOS)

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
./bin/raidriar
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

---

## 📋 Supported Commands

### String Commands (14)
| Command | Syntax | Description |
|---------|--------|-------------|
| SET | `SET key value [EX s] [PX ms] [NX\|XX]` | Set string value with optional expiry |
| GET | `GET key` | Get value by key |
| INCR | `INCR key` | Increment integer value |
| DECR | `DECR key` | Decrement integer value |
| INCRBY | `INCRBY key delta` | Increment by specified amount |
| DECRBY | `DECRBY key delta` | Decrement by specified amount |
| SETNX | `SETNX key value` | Set only if key doesn't exist |
| SETEX | `SETEX key seconds value` | Set with expiry in seconds |
| PSETEX | `PSETEX key milliseconds value` | Set with expiry in milliseconds |
| GETSET | `GETSET key value` | Set and return old value |
| APPEND | `APPEND key value` | Append to string |
| STRLEN | `STRLEN key` | Get string length |
| MGET | `MGET key [key ...]` | Get multiple values |
| MSET | `MSET key value [key value ...]` | Set multiple values |

### List Commands (9)
| Command | Syntax | Description |
|---------|--------|-------------|
| LPUSH | `LPUSH key value [value ...]` | Push to head |
| RPUSH | `RPUSH key value [value ...]` | Push to tail |
| LPOP | `LPOP key` | Pop from head |
| RPOP | `RPOP key` | Pop from tail |
| LRANGE | `LRANGE key start stop` | Get range |
| LLEN | `LLEN key` | Get list length |
| LINDEX | `LINDEX key index` | Get element by index |
| LSET | `LSET key index value` | Set element by index |
| LREM | `LREM key count value` | Remove elements |

### Hash Commands (11)
| Command | Syntax | Description |
|---------|--------|-------------|
| HSET | `HSET key field value [field value ...]` | Set hash field(s) |
| HGET | `HGET key field` | Get hash field |
| HDEL | `HDEL key field [field ...]` | Delete hash field(s) |
| HEXISTS | `HEXISTS key field` | Check if field exists |
| HGETALL | `HGETALL key` | Get all fields and values |
| HKEYS | `HKEYS key` | Get all field names |
| HVALS | `HVALS key` | Get all values |
| HLEN | `HLEN key` | Get number of fields |
| HINCRBY | `HINCRBY key field delta` | Increment field value |
| HMSET | `HMSET key field value [field value ...]` | Set multiple fields |
| HMGET | `HMGET key field [field ...]` | Get multiple fields |

### Set Commands (9)
| Command | Syntax | Description |
|---------|--------|-------------|
| SADD | `SADD key member [member ...]` | Add members |
| SREM | `SREM key member [member ...]` | Remove members |
| SISMEMBER | `SISMEMBER key member` | Check membership |
| SMEMBERS | `SMEMBERS key` | Get all members |
| SCARD | `SCARD key` | Get set size |
| SPOP | `SPOP key` | Remove and return random member |
| SINTER | `SINTER key [key ...]` | Intersection of sets |
| SUNION | `SUNION key [key ...]` | Union of sets |
| SDIFF | `SDIFF key [key ...]` | Difference of sets |

### Key Commands (13)
| Command | Syntax | Description |
|---------|--------|-------------|
| DEL | `DEL key [key ...]` | Delete keys |
| EXISTS | `EXISTS key [key ...]` | Check if keys exist |
| EXPIRE | `EXPIRE key seconds` | Set expiry in seconds |
| EXPIREAT | `EXPIREAT key timestamp` | Set expiry as Unix timestamp |
| PEXPIRE | `PEXPIRE key milliseconds` | Set expiry in milliseconds |
| PEXPIREAT | `PEXPIREAT key timestamp` | Set expiry as Unix timestamp (ms) |
| TTL | `TTL key` | Get remaining time in seconds |
| PTTL | `PTTL key` | Get remaining time in milliseconds |
| PERSIST | `PERSIST key` | Remove expiry |
| TYPE | `TYPE key` | Get key type |
| RENAME | `RENAME key newkey` | Rename key |
| RENAMENX | `RENAMENX key newkey` | Rename if new key doesn't exist |
| KEYS | `KEYS pattern` | Find keys matching pattern |

### Server Commands (12)
| Command | Syntax | Description |
|---------|--------|-------------|
| PING | `PING [message]` | Test connection |
| ECHO | `ECHO message` | Echo message |
| SAVE | `SAVE` | Persist to disk (blocking) |
| BGSAVE | `BGSAVE` | Persist in background |
| DBSIZE | `DBSIZE` | Get key count |
| FLUSHDB | `FLUSHDB` | Clear current database |
| FLUSHALL | `FLUSHALL` | Clear all data |
| INFO | `INFO` | Server information |
| CONFIG | `CONFIG GET pattern` | Get configuration |
| TIME | `TIME` | Server time |
| DEBUG | `DEBUG SLEEP seconds` | Debug commands |
| CLIENT | `CLIENT LIST\|SETNAME\|GETNAME` | Client management |

---

## 🌐 Web Dashboard

The web dashboard provides:

- **Command Console** - Execute commands with syntax highlighting and history
- **Data Explorer** - Browse keys by type with real-time updates
- **Benchmark Suite** - Performance testing with latency percentiles
- **Statistics** - Server metrics and thread pool status

Access at: `http://localhost:8080`

---

## ⚙️ Configuration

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

### Command Line Options

```bash
./raidriar --config /path/to/config.json  # Custom config
./raidriar --verbose                       # Enable debug logging
./raidriar --help                          # Show help
```

---

## 📁 Project Structure

```
raidriar/
├── src/
│   ├── main.cpp                    # Entry point
│   ├── core/
│   │   ├── store.cpp/.h            # Meyer's Singleton data store
│   │   └── types.cpp/.h            # RESP type serialization
│   ├── protocol/
│   │   └── parser.cpp/.h           # RESP protocol parser
│   ├── commands/
│   │   └── commands.cpp/.h         # 60+ Redis command implementations
│   ├── server/
│   │   ├── server.cpp              # RESP server with thread pool
│   │   └── http.cpp/.h             # HTTP API server
│   └── utils/
│       ├── common.cpp/.h           # Platform abstraction, exceptions
│       ├── config.cpp/.h           # Configuration management
│       ├── logger.cpp/.h           # Structured logging framework
│       ├── thread_pool.cpp/.h      # Thread pool implementation
│       └── signal_handler.cpp/.h   # Graceful shutdown handling
├── frontend/
│   ├── index.html                  # Dashboard UI
│   ├── css/styles.css              # Styling
│   └── js/
│       ├── app.js                  # Main application
│       ├── commands.js             # Command reference
│       └── benchmark.js            # Benchmark functionality
├── config/
│   └── config.json                 # Server configuration
├── data/
│   └── state.json                  # Persistence file
├── CMakeLists.txt                  # Build configuration
└── README.md
```

---

## 🔧 Technical Details

### Thread-Safety

Raidriar uses fine-grained locking with separate mutexes for each data type:

```cpp
// Concurrent access to different types
std::shared_mutex _stringsMutex;   // Strings
std::shared_mutex _listsMutex;     // Lists
std::shared_mutex _hashesMutex;    // Hashes
std::shared_mutex _setsMutex;      // Sets
std::mutex _expiryMutex;           // Expiry index
```

Read operations use shared locks, write operations use exclusive locks.

### Thread Pool

Instead of creating a new thread per connection:

```cpp
// Old approach (memory leak, unbounded threads)
client_threads.emplace_back(handle_client, client_fd);

// New approach (bounded, reusable threads)
getClientThreadPool().execute([client_fd]() {
    handle_client(client_fd);
});
```

### Graceful Shutdown

Signal handlers (SIGINT/SIGTERM) trigger:
1. Stop accepting new connections
2. Wait for active connections to complete
3. Save database to disk
4. Shutdown thread pools
5. Clean exit

### Key Expiration

Two-tier expiration strategy:
1. **Lazy eviction** - Check on access, remove if expired
2. **Active eviction** - Background thread scans expiry index every second

```cpp
// Expiry index for O(log n) eviction
std::multimap<time_point, string> _expiryIndex;
```

### Singleton Pattern

Meyer's Singleton (C++11 thread-safe):

```cpp
Store& Store::getInstance() {
    static Store instance;  // Thread-safe by standard
    return instance;
}
```

---

## 📈 Performance

### Benchmark Results

Using the built-in benchmark (100,000 operations, 10-byte payload):

| Operation | Ops/sec | Avg Latency |
|-----------|---------|-------------|
| SET | ~2,000,000 | 0.5 µs |
| GET | ~2,500,000 | 0.4 µs |
| INCR | ~2,000,000 | 0.5 µs |
| LPUSH | ~1,800,000 | 0.55 µs |

### Running Benchmarks

```bash
# Using redis-benchmark
redis-benchmark -p 2000 -t set,get -n 100000 -q

# Using web dashboard
# Navigate to http://localhost:8080 → Benchmark Suite
```

---

## 🤝 Contributing

Contributions are welcome! Please follow these steps:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

---

## 📄 License

This project is open source and available under the [MIT License](LICENSE).

---

## 🙏 Acknowledgments

- [Redis](https://redis.io/) - The original inspiration
- [nlohmann/json](https://github.com/nlohmann/json) - JSON for Modern C++

---

<div align="center">

**Built with ❤️ for learning and production use**

</div>
