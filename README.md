<div align="center">

<pre>
██████╗  █████╗ ██╗██████╗ ██████╗ ██╗ █████╗ ██████╗ 
██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗
██████╔╝███████║██║██║  ██║██████╔╝██║███████║██████╔╝
██╔══██╗██╔══██║██║██║  ██║██╔══██╗██║██╔══██║██╔══██╗
██║  ██║██║  ██║██║██████╔╝██║  ██║██║██║  ██║██║  ██║
╚═╝  ╚═╝╚═╝  ╚═╝╚═╝╚═════╝ ╚═╝  ╚═╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝
</pre>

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

Get Raidriar running in under 2 minutes.

### Step 1: Prerequisites

Make sure you have these installed:

| Tool | Required Version | Download |
|------|------------------|----------|
| **C++ Compiler** | GCC 9+ / Clang 10+ | [MinGW-w64](https://www.mingw-w64.org/) (Windows) |
| **CMake** | 3.14 or higher | [cmake.org](https://cmake.org/download/) |

> 💡 **Windows Users:** We recommend using [MSYS2](https://www.msys2.org/) with MinGW-w64 for the best experience.

### Step 2: Clone & Build

**Windows (PowerShell)**

```powershell
# 1. Clone the repository
git clone https://github.com/PrathameshK1/Raidriar.git
cd Raidriar

# 2. Create build directory
mkdir build
cd build

# 3. Generate build files
cmake -G "MinGW Makefiles" ..

# 4. Compile (uses 4 parallel jobs)
mingw32-make -j4
```

**Linux / macOS**

```bash
# 1. Clone the repository
git clone https://github.com/PrathameshK1/Raidriar.git
cd Raidriar

# 2. Create build directory and compile
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### Step 3: Start the Server

```bash
# From the project root directory
cd ..

# Windows
.\build\bin\raidriar.exe

# Linux/macOS
./build/bin/raidriar
```

You should see this output:

```
██████╗  █████╗ ██╗██████╗ ██████╗ ██╗ █████╗ ██████╗ 
██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗██║██╔══██╗██╔══██╗
██████╔╝███████║██║██║  ██║██████╔╝██║███████║██████╔╝
██╔══██╗██╔══██║██║██║  ██║██╔══██╗██║██╔══██║██╔══██╗
██║  ██║██║  ██║██║██████╔╝██║  ██║██║██║  ██║██║  ██║
╚═╝  ╚═╝╚═╝  ╚═╝╚═╝╚═════╝ ╚═╝  ╚═╝╚═╝╚═╝  ╚═╝╚═╝  ╚═╝
                                                v1.0.0

[INFO] RESP server listening on port: 2000
[INFO] HTTP API server listening on port: 8080
[INFO] Raidriar is ready to accept connections.
```

### Step 4: Open the Web Dashboard

🎉 **You're ready!** Open your browser and go to:

### **👉 [http://localhost:8080](http://localhost:8080)**

This opens the **Raidriar Dashboard** where you can:

- **Execute commands** in the interactive console
- **Browse data** stored in the database
- **Run benchmarks** to test performance

### Try Your First Commands

In the web dashboard console, try:

```
PING                        → PONG
SET name "Raidriar"         → OK
GET name                    → "Raidriar"
INCR counter                → 1
LPUSH mylist "hello"        → 1
```

> 📖 See [docs/SAMPLE_COMMANDS.md](docs/SAMPLE_COMMANDS.md) for a complete list of example commands.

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
