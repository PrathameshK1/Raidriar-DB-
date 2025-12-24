/**
 * Raidriar Dashboard - Commands Module
 * Command reference and auto-complete functionality
 */

const COMMANDS = {
    SET: {
        syntax: 'SET key value [EX seconds | PX milliseconds | EXAT timestamp | PXAT timestamp]',
        description: 'Set the string value of a key',
        examples: [
            'SET mykey "Hello"',
            'SET counter 100',
            'SET temp "value" EX 60'
        ]
    },
    GET: {
        syntax: 'GET key',
        description: 'Get the value of a key',
        examples: ['GET mykey']
    },
    DEL: {
        syntax: 'DEL key [key ...]',
        description: 'Delete one or more keys',
        examples: ['DEL key1 key2 key3']
    },
    EXISTS: {
        syntax: 'EXISTS key [key ...]',
        description: 'Determine if key(s) exist',
        examples: ['EXISTS mykey', 'EXISTS key1 key2']
    },
    INCR: {
        syntax: 'INCR key',
        description: 'Increment the integer value of a key by one',
        examples: ['INCR counter']
    },
    DECR: {
        syntax: 'DECR key',
        description: 'Decrement the integer value of a key by one',
        examples: ['DECR counter']
    },
    LPUSH: {
        syntax: 'LPUSH key element [element ...]',
        description: 'Prepend one or more elements to a list',
        examples: ['LPUSH mylist "world" "hello"']
    },
    RPUSH: {
        syntax: 'RPUSH key element [element ...]',
        description: 'Append one or more elements to a list',
        examples: ['RPUSH mylist "hello" "world"']
    },
    LRANGE: {
        syntax: 'LRANGE key start stop',
        description: 'Get a range of elements from a list',
        examples: ['LRANGE mylist 0 -1', 'LRANGE mylist 0 2']
    },
    SAVE: {
        syntax: 'SAVE',
        description: 'Synchronously save the database to disk',
        examples: ['SAVE']
    },
    KEYS: {
        syntax: 'KEYS pattern',
        description: 'Find all keys matching the given pattern',
        examples: ['KEYS *']
    },
    PING: {
        syntax: 'PING [message]',
        description: 'Ping the server',
        examples: ['PING', 'PING "hello"']
    },
    ECHO: {
        syntax: 'ECHO message',
        description: 'Echo the given string',
        examples: ['ECHO "Hello World"']
    },
    DBSIZE: {
        syntax: 'DBSIZE',
        description: 'Return the number of keys in the database',
        examples: ['DBSIZE']
    },
    FLUSHDB: {
        syntax: 'FLUSHDB',
        description: 'Remove all keys from the current database',
        examples: ['FLUSHDB']
    },
    INFO: {
        syntax: 'INFO',
        description: 'Get information and statistics about the server',
        examples: ['INFO']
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
    getAutocompleteSuggestions
};

