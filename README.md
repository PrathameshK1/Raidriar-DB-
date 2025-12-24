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

### A Redis-compatible in-memory database built from scratch in C++17

[![C++17](https://img.shields.io/badge/C++-17-blue.svg?style=flat-square)](https://en.cppreference.com/w/cpp/17)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg?style=flat-square)]()

[Getting Started](#-getting-started) •
[Commands](#-supported-commands) •
[Web Dashboard](#-web-dashboard) •
[Architecture](#-architecture) •
[Contributing](#-contributing)

</div>

---

## What is Raidriar?

Raidriar is a **lightweight, Redis-compatible key-value store** that you can use as a drop-in replacement for Redis in development or learning environments. It implements the RESP protocol, which means you can connect using any Redis client library.

**Why Raidriar?**

- 🎓 **Learn** how databases work under the hood
- 🔧 **Experiment** without installing Redis
- 🚀 **Fast** — 2M+ ops/sec on a single machine
- 📦 **Zero dependencies** — just C++17 and CMake

---

## ⚡ Getting Started

### Prerequisites

| Requirement | Version |
|-------------|---------|
| C++ Compiler | GCC 9+ / Clang 10+ / MSVC 2019+ |
| CMake | 3.14+ |
| Windows Only | MinGW-w64 or MSYS2 |

### Build & Run

<details>
<summary><b>Windows (PowerShell)</b></summary>

```powershell
# Clone the repository
git clone https://github.com/PrathameshK1/Raidriar.git
cd Raidriar

# Build
mkdir build; cd build
cmake -G "MinGW Makefiles" ..
mingw32-make -j4

# Run
cd ..
.\build\bin\raidriar.exe
```

</details>

<details>
<summary><b>Linux / macOS</b></summary>

```bash
# Clone the repository
git clone https://github.com/PrathameshK1/Raidriar.git
cd Raidriar

# Build
mkdir build && cd build
cmake ..
make -j$(nproc)

# Run
./bin/raidriar
```

</details>

### Verify Installation

Once running, you'll see:

```
  ██████╗  █████╗ ██╗██████╗ ██████╗ ██╗ █████╗ ██████╗ 
  ██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗
  ██████╔╝███████║██║██║  ██║██████╔╝██║███████║██████╔╝
  ██╔══██╗██╔══██║██║██║  ██║██╔══██╗██║██╔══██║██╔══██╗
  ██║  ██║██║  ██║██║██████╔╝██║  ██║██║██║  ██║██║  ██║
  ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝╚═════╝ ╚═╝  ╚═╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝

[INFO] RESP server listening on port: 2000
[INFO] HTTP API server listening on port: 8080
[INFO] Raidriar is ready to accept connections.
```

**Open the Web Dashboard:** [http://localhost:8080](http://localhost:8080)

Try some commands in the console:

```
raidriar> PING
PONG

raidriar> SET hello "world"
OK

raidriar> GET hello
"world"
```

---

## 📋 Supported Commands

Raidriar supports **60+ Redis commands** across 5 categories:

### Strings
```
SET  GET  INCR  DECR  APPEND  STRLEN  MGET  MSET  SETNX  SETEX  GETSET
```

### Lists
```
LPUSH  RPUSH  LPOP  RPOP  LRANGE  LLEN  LINDEX  LSET  LREM
```

### Hashes
```
HSET  HGET  HDEL  HGETALL  HKEYS  HVALS  HLEN  HMSET  HMGET  HINCRBY
```

### Sets
```
SADD  SREM  SMEMBERS  SISMEMBER  SCARD  SPOP  SINTER  SUNION  SDIFF
```

### Keys & Server
```
DEL  EXISTS  EXPIRE  TTL  TYPE  KEYS  RENAME  PING  INFO  DBSIZE  FLUSHDB
```

> 📖 See [docs/SAMPLE_COMMANDS.md](docs/SAMPLE_COMMANDS.md) for usage examples.

---

## 🌐 Web Dashboard

Access the built-in dashboard at **http://localhost:8080**

<table>
<tr>
<td width="50%">

**Command Console**
- Execute Redis commands
- Syntax highlighting
- Command history (↑/↓ arrows)

</td>
<td width="50%">

**Benchmark Suite**
- Run performance tests
- View latency percentiles
- Compare with Redis

</td>
</tr>
</table>

---

## 📊 Architecture

```
                         ┌─────────────────────────┐
                         │    RAIDRIAR SERVER      │
                         └───────────┬─────────────┘
                                     │
           ┌─────────────────────────┼─────────────────────────┐
           │                         │                         │
           ▼                         ▼                         ▼
    ╔═════════════╗          ╔═════════════╗          ╔═════════════╗
    ║ RESP Server ║          ║ HTTP Server ║          ║  Background ║
    ║  Port 2000  ║          ║  Port 8080  ║          ║   Threads   ║
    ╚══════╤══════╝          ╚══════╤══════╝          ╚══════╤══════╝
           │                         │                         │
           └─────────────────────────┼─────────────────────────┘
                                     │
                                     ▼
                         ╔═════════════════════╗
                         ║    THREAD POOL      ║
                         ║  (Worker Threads)   ║
                         ╚══════════╤══════════╝
                                    │
                                    ▼
                         ╔═════════════════════╗
                         ║   COMMAND ROUTER    ║
                         ║   (60+ Commands)    ║
                         ╚══════════╤══════════╝
                                    │
                                    ▼
    ╔═══════════════════════════════════════════════════════════════╗
    ║                        DATA STORE                              ║
    ║                                                                ║
    ║   ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐      ║
    ║   │ Strings  │  │  Lists   │  │  Hashes  │  │   Sets   │      ║
    ║   └──────────┘  └──────────┘  └──────────┘  └──────────┘      ║
    ║                                                                ║
    ║   ┌────────────────────────────────────────────────────────┐  ║
    ║   │         Expiry Index (TTL Management)                  │  ║
    ║   └────────────────────────────────────────────────────────┘  ║
    ╚════════════════════════════╤══════════════════════════════════╝
                                 │
                                 ▼
                      ╔═════════════════════╗
                      ║   PERSISTENCE       ║
                      ║   (JSON Snapshot)   ║
                      ╚═════════════════════╝
```

### Key Design Decisions

| Component | Implementation | Why? |
|-----------|---------------|------|
| **Thread Pool** | Fixed worker threads | Prevents thread explosion under load |
| **Locking** | Per-datatype RW mutex | Allows concurrent reads, exclusive writes |
| **Expiry** | Lazy + Active eviction | Balance between accuracy and performance |
| **Persistence** | JSON snapshots | Human-readable, easy debugging |
| **Singleton Store** | Meyer's Singleton | Thread-safe by C++11 standard |

---

## ⚙️ Configuration

Edit `config/config.json`:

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
| `port` | 2000 | RESP protocol port |
| `http_port` | 8080 | Web dashboard port |
| `snapshot_period` | 5 | Auto-save interval (minutes) |
| `statefile` | state.json | Persistence filename |

---

## 📈 Performance

Benchmarked on a standard desktop (Intel i7, 16GB RAM):

| Operation | Throughput | Avg Latency |
|-----------|------------|-------------|
| SET | ~2,000,000 ops/sec | 0.5 µs |
| GET | ~2,500,000 ops/sec | 0.4 µs |
| INCR | ~2,000,000 ops/sec | 0.5 µs |
| LPUSH | ~1,800,000 ops/sec | 0.55 µs |

**Run your own benchmark:**

Use the **Web Dashboard → Benchmark tab** at [http://localhost:8080](http://localhost:8080)

---

## 📁 Project Structure

```
raidriar/
├── src/
│   ├── main.cpp              # Entry point
│   ├── core/
│   │   ├── store.cpp         # Data store (Singleton)
│   │   └── types.cpp         # RESP serialization
│   ├── commands/
│   │   └── commands.cpp      # Command implementations
│   ├── server/
│   │   ├── server.cpp        # RESP server
│   │   └── http.cpp          # HTTP API server
│   ├── protocol/
│   │   └── parser.cpp        # RESP parser
│   └── utils/
│       ├── config.cpp        # Configuration
│       ├── logger.cpp        # Logging
│       ├── thread_pool.cpp   # Thread pool
│       └── signal_handler.cpp
├── frontend/                 # Web dashboard
├── config/                   # Configuration files
├── docs/                     # Documentation
└── CMakeLists.txt
```

---

## 🤝 Contributing

Contributions are welcome! Here's how:

1. **Fork** the repository
2. **Create** a feature branch: `git checkout -b feature/my-feature`
3. **Commit** your changes: `git commit -m 'Add my feature'`
4. **Push** to the branch: `git push origin feature/my-feature`
5. **Open** a Pull Request

### Ideas for Contribution

- [ ] Add more Redis commands (ZADD, ZRANGE, etc.)
- [ ] Implement Pub/Sub
- [ ] Add clustering support
- [ ] Improve persistence (RDB/AOF formats)
- [ ] Add authentication

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 🙏 Acknowledgments

- [Redis](https://redis.io/) — The inspiration
- [nlohmann/json](https://github.com/nlohmann/json) — JSON for Modern C++

---

<div align="center">

**Built for learning. Built with ❤️**

⭐ Star this repo if you find it useful!

</div>
