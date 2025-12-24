/**
 * Raidriar Dashboard - Commands Module
 * Command reference and auto-complete functionality
 */

const COMMANDS = {
    // String Commands
    SET: {
        syntax: 'SET key value [EX seconds | PX milliseconds] [NX|XX]',
        description: 'Set the string value of a key',
        examples: ['SET mykey "Hello"', 'SET counter 100', 'SET temp "value" EX 60', 'SET key "val" NX'],
        category: 'String'
    },
    GET: {
        syntax: 'GET key',
        description: 'Get the value of a key',
        examples: ['GET mykey'],
        category: 'String'
    },
    INCR: {
        syntax: 'INCR key',
        description: 'Increment the integer value of a key by one',
        examples: ['INCR counter'],
        category: 'String'
    },
    DECR: {
        syntax: 'DECR key',
        description: 'Decrement the integer value of a key by one',
        examples: ['DECR counter'],
        category: 'String'
    },
    INCRBY: {
        syntax: 'INCRBY key increment',
        description: 'Increment the integer value by the given amount',
        examples: ['INCRBY counter 5'],
        category: 'String'
    },
    DECRBY: {
        syntax: 'DECRBY key decrement',
        description: 'Decrement the integer value by the given amount',
        examples: ['DECRBY counter 5'],
        category: 'String'
    },
    SETNX: {
        syntax: 'SETNX key value',
        description: 'Set the value only if the key does not exist',
        examples: ['SETNX mykey "Hello"'],
        category: 'String'
    },
    SETEX: {
        syntax: 'SETEX key seconds value',
        description: 'Set key to hold value with expiry in seconds',
        examples: ['SETEX mykey 60 "Hello"'],
        category: 'String'
    },
    PSETEX: {
        syntax: 'PSETEX key milliseconds value',
        description: 'Set key to hold value with expiry in milliseconds',
        examples: ['PSETEX mykey 60000 "Hello"'],
        category: 'String'
    },
    GETSET: {
        syntax: 'GETSET key value',
        description: 'Set a new value and return the old value',
        examples: ['GETSET mykey "newvalue"'],
        category: 'String'
    },
    APPEND: {
        syntax: 'APPEND key value',
        description: 'Append a value to a key',
        examples: ['APPEND mykey " World"'],
        category: 'String'
    },
    STRLEN: {
        syntax: 'STRLEN key',
        description: 'Get the length of the value stored at a key',
        examples: ['STRLEN mykey'],
        category: 'String'
    },
    MGET: {
        syntax: 'MGET key [key ...]',
        description: 'Get the values of multiple keys',
        examples: ['MGET key1 key2 key3'],
        category: 'String'
    },
    MSET: {
        syntax: 'MSET key value [key value ...]',
        description: 'Set multiple keys to multiple values',
        examples: ['MSET key1 "val1" key2 "val2"'],
        category: 'String'
    },
    
    // List Commands
    LPUSH: {
        syntax: 'LPUSH key element [element ...]',
        description: 'Prepend one or more elements to a list',
        examples: ['LPUSH mylist "world" "hello"'],
        category: 'List'
    },
    RPUSH: {
        syntax: 'RPUSH key element [element ...]',
        description: 'Append one or more elements to a list',
        examples: ['RPUSH mylist "hello" "world"'],
        category: 'List'
    },
    LPOP: {
        syntax: 'LPOP key',
        description: 'Remove and return the first element',
        examples: ['LPOP mylist'],
        category: 'List'
    },
    RPOP: {
        syntax: 'RPOP key',
        description: 'Remove and return the last element',
        examples: ['RPOP mylist'],
        category: 'List'
    },
    LRANGE: {
        syntax: 'LRANGE key start stop',
        description: 'Get a range of elements from a list',
        examples: ['LRANGE mylist 0 -1', 'LRANGE mylist 0 2'],
        category: 'List'
    },
    LLEN: {
        syntax: 'LLEN key',
        description: 'Get the length of a list',
        examples: ['LLEN mylist'],
        category: 'List'
    },
    LINDEX: {
        syntax: 'LINDEX key index',
        description: 'Get an element from a list by its index',
        examples: ['LINDEX mylist 0'],
        category: 'List'
    },
    LSET: {
        syntax: 'LSET key index element',
        description: 'Set the value of an element by its index',
        examples: ['LSET mylist 0 "newvalue"'],
        category: 'List'
    },
    LREM: {
        syntax: 'LREM key count element',
        description: 'Remove elements from a list',
        examples: ['LREM mylist 2 "value"'],
        category: 'List'
    },
    
    // Hash Commands
    HSET: {
        syntax: 'HSET key field value [field value ...]',
        description: 'Set the value of a hash field',
        examples: ['HSET user:1 name "John" age 30'],
        category: 'Hash'
    },
    HGET: {
        syntax: 'HGET key field',
        description: 'Get the value of a hash field',
        examples: ['HGET user:1 name'],
        category: 'Hash'
    },
    HDEL: {
        syntax: 'HDEL key field [field ...]',
        description: 'Delete one or more hash fields',
        examples: ['HDEL user:1 name age'],
        category: 'Hash'
    },
    HEXISTS: {
        syntax: 'HEXISTS key field',
        description: 'Determine if a hash field exists',
        examples: ['HEXISTS user:1 name'],
        category: 'Hash'
    },
    HGETALL: {
        syntax: 'HGETALL key',
        description: 'Get all fields and values in a hash',
        examples: ['HGETALL user:1'],
        category: 'Hash'
    },
    HKEYS: {
        syntax: 'HKEYS key',
        description: 'Get all field names in a hash',
        examples: ['HKEYS user:1'],
        category: 'Hash'
    },
    HVALS: {
        syntax: 'HVALS key',
        description: 'Get all values in a hash',
        examples: ['HVALS user:1'],
        category: 'Hash'
    },
    HLEN: {
        syntax: 'HLEN key',
        description: 'Get the number of fields in a hash',
        examples: ['HLEN user:1'],
        category: 'Hash'
    },
    HINCRBY: {
        syntax: 'HINCRBY key field increment',
        description: 'Increment the integer value of a hash field',
        examples: ['HINCRBY user:1 age 1'],
        category: 'Hash'
    },
    HMSET: {
        syntax: 'HMSET key field value [field value ...]',
        description: 'Set multiple hash fields',
        examples: ['HMSET user:1 name "John" age 30'],
        category: 'Hash'
    },
    HMGET: {
        syntax: 'HMGET key field [field ...]',
        description: 'Get values of multiple hash fields',
        examples: ['HMGET user:1 name age'],
        category: 'Hash'
    },
    
    // Set Commands
    SADD: {
        syntax: 'SADD key member [member ...]',
        description: 'Add one or more members to a set',
        examples: ['SADD myset "hello" "world"'],
        category: 'Set'
    },
    SREM: {
        syntax: 'SREM key member [member ...]',
        description: 'Remove one or more members from a set',
        examples: ['SREM myset "hello"'],
        category: 'Set'
    },
    SISMEMBER: {
        syntax: 'SISMEMBER key member',
        description: 'Determine if a value is a member of a set',
        examples: ['SISMEMBER myset "hello"'],
        category: 'Set'
    },
    SMEMBERS: {
        syntax: 'SMEMBERS key',
        description: 'Get all members in a set',
        examples: ['SMEMBERS myset'],
        category: 'Set'
    },
    SCARD: {
        syntax: 'SCARD key',
        description: 'Get the number of members in a set',
        examples: ['SCARD myset'],
        category: 'Set'
    },
    SPOP: {
        syntax: 'SPOP key',
        description: 'Remove and return a random member',
        examples: ['SPOP myset'],
        category: 'Set'
    },
    SINTER: {
        syntax: 'SINTER key [key ...]',
        description: 'Intersect multiple sets',
        examples: ['SINTER set1 set2'],
        category: 'Set'
    },
    SUNION: {
        syntax: 'SUNION key [key ...]',
        description: 'Add multiple sets',
        examples: ['SUNION set1 set2'],
        category: 'Set'
    },
    SDIFF: {
        syntax: 'SDIFF key [key ...]',
        description: 'Subtract multiple sets',
        examples: ['SDIFF set1 set2'],
        category: 'Set'
    },
    
    // Key Commands
    DEL: {
        syntax: 'DEL key [key ...]',
        description: 'Delete one or more keys',
        examples: ['DEL key1 key2 key3'],
        category: 'Key'
    },
    EXISTS: {
        syntax: 'EXISTS key [key ...]',
        description: 'Determine if key(s) exist',
        examples: ['EXISTS mykey', 'EXISTS key1 key2'],
        category: 'Key'
    },
    EXPIRE: {
        syntax: 'EXPIRE key seconds',
        description: 'Set a key\'s time to live in seconds',
        examples: ['EXPIRE mykey 60'],
        category: 'Key'
    },
    EXPIREAT: {
        syntax: 'EXPIREAT key timestamp',
        description: 'Set the expiration as a UNIX timestamp',
        examples: ['EXPIREAT mykey 1735689600'],
        category: 'Key'
    },
    PEXPIRE: {
        syntax: 'PEXPIRE key milliseconds',
        description: 'Set a key\'s time to live in milliseconds',
        examples: ['PEXPIRE mykey 60000'],
        category: 'Key'
    },
    TTL: {
        syntax: 'TTL key',
        description: 'Get the time to live for a key in seconds',
        examples: ['TTL mykey'],
        category: 'Key'
    },
    PTTL: {
        syntax: 'PTTL key',
        description: 'Get the time to live for a key in milliseconds',
        examples: ['PTTL mykey'],
        category: 'Key'
    },
    PERSIST: {
        syntax: 'PERSIST key',
        description: 'Remove the expiration from a key',
        examples: ['PERSIST mykey'],
        category: 'Key'
    },
    TYPE: {
        syntax: 'TYPE key',
        description: 'Determine the type stored at key',
        examples: ['TYPE mykey'],
        category: 'Key'
    },
    RENAME: {
        syntax: 'RENAME key newkey',
        description: 'Rename a key',
        examples: ['RENAME oldkey newkey'],
        category: 'Key'
    },
    RENAMENX: {
        syntax: 'RENAMENX key newkey',
        description: 'Rename a key only if the new key does not exist',
        examples: ['RENAMENX oldkey newkey'],
        category: 'Key'
    },
    KEYS: {
        syntax: 'KEYS pattern',
        description: 'Find all keys matching the given pattern',
        examples: ['KEYS *', 'KEYS user:*', 'KEYS *name*'],
        category: 'Key'
    },
    
    // Server Commands
    PING: {
        syntax: 'PING [message]',
        description: 'Ping the server',
        examples: ['PING', 'PING "hello"'],
        category: 'Server'
    },
    ECHO: {
        syntax: 'ECHO message',
        description: 'Echo the given string',
        examples: ['ECHO "Hello World"'],
        category: 'Server'
    },
    SAVE: {
        syntax: 'SAVE',
        description: 'Synchronously save the database to disk',
        examples: ['SAVE'],
        category: 'Server'
    },
    BGSAVE: {
        syntax: 'BGSAVE',
        description: 'Asynchronously save the database to disk',
        examples: ['BGSAVE'],
        category: 'Server'
    },
    DBSIZE: {
        syntax: 'DBSIZE',
        description: 'Return the number of keys in the database',
        examples: ['DBSIZE'],
        category: 'Server'
    },
    FLUSHDB: {
        syntax: 'FLUSHDB',
        description: 'Remove all keys from the current database',
        examples: ['FLUSHDB'],
        category: 'Server'
    },
    FLUSHALL: {
        syntax: 'FLUSHALL',
        description: 'Remove all keys from all databases',
        examples: ['FLUSHALL'],
        category: 'Server'
    },
    INFO: {
        syntax: 'INFO',
        description: 'Get information and statistics about the server',
        examples: ['INFO'],
        category: 'Server'
    },
    TIME: {
        syntax: 'TIME',
        description: 'Return the current server time',
        examples: ['TIME'],
        category: 'Server'
    },
    CONFIG: {
        syntax: 'CONFIG GET pattern',
        description: 'Get the value of a configuration parameter',
        examples: ['CONFIG GET save'],
        category: 'Server'
    }
};

/**
 * Get command info
 */
function getCommandInfo(cmd) {
    return COMMANDS[cmd.toUpperCase()] || null;
}

/**
 * Get all command names
 */
function getAllCommandNames() {
    return Object.keys(COMMANDS);
}

/**
 * Get commands by category
 */
function getCommandsByCategory(category) {
    return Object.entries(COMMANDS)
        .filter(([_, info]) => info.category === category)
        .map(([name, _]) => name);
}

/**
 * Get all categories
 */
function getAllCategories() {
    const categories = new Set();
    Object.values(COMMANDS).forEach(cmd => categories.add(cmd.category));
    return Array.from(categories);
}

/**
 * Auto-complete suggestions for a partial command
 */
function getAutocompleteSuggestions(partial) {
    const upper = partial.toUpperCase();
    return Object.keys(COMMANDS).filter(cmd => cmd.startsWith(upper));
}

// Export for use in other modules
window.CommandsModule = {
    COMMANDS,
    getCommandInfo,
    getAllCommandNames,
    getCommandsByCategory,
    getAllCategories,
    getAutocompleteSuggestions
};
