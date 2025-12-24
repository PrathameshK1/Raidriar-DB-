# Raidriar Sample Commands

A comprehensive list of commands you can test in the Raidriar console.

---

## 🔗 Connection & Server

```bash
PING                          # Test connection → PONG
INFO                          # Server information
DBSIZE                        # Number of keys in database
FLUSHDB                       # Clear all data (use with caution!)
```

---

## 📝 String Operations

```bash
# Basic SET/GET
SET name "Prathamesh"         # Store a string
GET name                      # Retrieve → "Prathamesh"
SET age 25                    # Store a number as string
GET age                       # Retrieve → "25"

# Multiple keys
SET user:1:name "Alice"
SET user:1:email "alice@example.com"
SET user:2:name "Bob"
SET user:2:email "bob@example.com"

# With expiration
SETEX session:abc123 3600 "user_data"    # Expires in 3600 seconds
PSETEX temp:key 5000 "expires_in_5sec"   # Expires in 5000 milliseconds

# Increment/Decrement
SET counter 10
INCR counter                  # → 11
INCRBY counter 5              # → 16
DECR counter                  # → 15
DECRBY counter 3              # → 12

# String operations
SET greeting "Hello"
APPEND greeting " World"      # → "Hello World"
STRLEN greeting               # → 11

# Check existence
EXISTS name                   # → 1 (exists) or 0 (not exists)
TYPE name                     # → string

# Delete
DEL name                      # Delete single key
DEL user:1:name user:1:email  # Delete multiple keys
```

---

## 📋 List Operations

```bash
# Push elements
LPUSH tasks "Task 1"          # Push to left (head)
LPUSH tasks "Task 2"          # → [Task 2, Task 1]
RPUSH tasks "Task 3"          # Push to right (tail) → [Task 2, Task 1, Task 3]

# Multiple push
LPUSH queue "a" "b" "c"       # → [c, b, a]
RPUSH queue "x" "y" "z"       # → [c, b, a, x, y, z]

# Get elements
LRANGE tasks 0 -1             # Get all elements
LRANGE tasks 0 2              # Get first 3 elements
LINDEX tasks 0                # Get first element
LINDEX tasks -1               # Get last element

# List info
LLEN tasks                    # Get list length

# Pop elements
LPOP tasks                    # Remove and return first element
RPOP tasks                    # Remove and return last element

# Modify list
LSET tasks 0 "Updated Task"   # Set element at index 0
LTRIM tasks 0 4               # Keep only first 5 elements
```

---

## 🗂️ Hash Operations

```bash
# Set hash fields
HSET user:100 name "John"
HSET user:100 email "john@example.com"
HSET user:100 age "30"

# Set multiple fields at once
HMSET user:101 name "Jane" email "jane@example.com" age "28"

# Get hash fields
HGET user:100 name            # → "John"
HMGET user:100 name email     # Get multiple fields
HGETALL user:100              # Get all fields and values

# Hash info
HLEN user:100                 # Number of fields
HEXISTS user:100 email        # Check if field exists
HKEYS user:100                # Get all field names
HVALS user:100                # Get all values

# Increment hash field
HSET user:100 visits 0
HINCRBY user:100 visits 1     # → 1
HINCRBY user:100 visits 5     # → 6

# Delete hash field
HDEL user:100 age
```

---

## 🎯 Set Operations

```bash
# Add members
SADD tags "redis" "database" "nosql"
SADD colors "red" "blue" "green"

# Get members
SMEMBERS tags                 # Get all members
SISMEMBER tags "redis"        # Check membership → 1 or 0
SCARD tags                    # Get set size

# Random members
SRANDMEMBER tags              # Get random member
SRANDMEMBER tags 2            # Get 2 random members

# Remove members
SREM tags "nosql"             # Remove specific member
SPOP tags                     # Remove and return random member

# Set operations
SADD set1 "a" "b" "c"
SADD set2 "b" "c" "d"
SUNION set1 set2              # Union → [a, b, c, d]
SINTER set1 set2              # Intersection → [b, c]
SDIFF set1 set2               # Difference → [a]
```

---

## 🔑 Key Management

```bash
# List keys
KEYS *                        # All keys (use with caution in production)
KEYS user:*                   # Keys matching pattern
KEYS *name*                   # Keys containing "name"

# Key operations
EXISTS mykey                  # Check if key exists
TYPE mykey                    # Get key type
RENAME oldkey newkey          # Rename a key
DEL key1 key2 key3            # Delete multiple keys

# Expiration
EXPIRE mykey 60               # Set expiration (60 seconds)
PEXPIRE mykey 5000            # Set expiration (5000 ms)
TTL mykey                     # Get remaining time (seconds)
PTTL mykey                    # Get remaining time (milliseconds)
PERSIST mykey                 # Remove expiration
```

---

## 🧪 Test Scenarios

### Scenario 1: User Session Management
```bash
# Create session
SET session:user123 '{"userId": 123, "role": "admin"}'
EXPIRE session:user123 3600

# Check session
GET session:user123
TTL session:user123

# Extend session
EXPIRE session:user123 7200
```

### Scenario 2: Shopping Cart
```bash
# Add items to cart
LPUSH cart:user1 "product:101"
LPUSH cart:user1 "product:102"
LPUSH cart:user1 "product:103"

# View cart
LRANGE cart:user1 0 -1

# Remove item
LREM cart:user1 1 "product:102"

# Clear cart
DEL cart:user1
```

### Scenario 3: User Profile with Hash
```bash
# Create profile
HMSET profile:1001 username "gamer123" score 0 level 1 coins 100

# Update score
HINCRBY profile:1001 score 50
HINCRBY profile:1001 level 1
HINCRBY profile:1001 coins -10

# Get profile
HGETALL profile:1001
```

### Scenario 4: Tag System
```bash
# Add tags to posts
SADD post:1:tags "technology" "programming" "tutorial"
SADD post:2:tags "technology" "news" "update"
SADD post:3:tags "programming" "python" "tutorial"

# Find common tags
SINTER post:1:tags post:3:tags

# All unique tags
SUNION post:1:tags post:2:tags post:3:tags
```

### Scenario 5: Rate Limiting
```bash
# Track API calls
SET ratelimit:user:123 0
EXPIRE ratelimit:user:123 60

# Increment on each call
INCR ratelimit:user:123

# Check count (reject if > 100)
GET ratelimit:user:123
```

---

## 📊 Benchmark Commands

Run these in a terminal (not the web console):

```bash
# Basic benchmark
redis-benchmark -p 2000 -t set,get -n 100000 -q

# Detailed benchmark
redis-benchmark -p 2000 -t set,get,incr,lpush -n 50000 -c 50

# Pipeline benchmark
redis-benchmark -p 2000 -t set -n 100000 -P 16 -q
```

---

## 💡 Tips

1. **Case Insensitive**: Commands work in both UPPERCASE and lowercase
2. **Quotes**: Use quotes for values with spaces: `SET key "hello world"`
3. **Patterns**: Use `*` as wildcard in KEYS command
4. **Bulk Operations**: Use M-prefixed commands (MSET, MGET, HMSET) for efficiency
5. **TTL**: Use TTL/PTTL to check expiration, -1 means no expiry, -2 means key doesn't exist

---

*Happy Testing! 🚀*

