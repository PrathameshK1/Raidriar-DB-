/**
 * Raidriar Dashboard - Main Application
 */

const API_BASE = 'http://localhost:8080';

// State
const state = {
    connected: false,
    commandHistory: [],
    historyIndex: -1,
    selectedKey: null,
};

// DOM Elements
const elements = {
    connectionStatus: document.getElementById('connection-status'),
    respPort: document.getElementById('resp-port'),
    httpPort: document.getElementById('http-port'),
    consoleInput: document.getElementById('console-input'),
    consoleOutput: document.getElementById('console-output'),
    clearConsole: document.getElementById('clear-console'),
    refreshKeys: document.getElementById('refresh-keys'),
    keysList: document.getElementById('keys-list'),
    keyDetail: document.getElementById('key-detail'),
    detailKeyName: document.getElementById('detail-key-name'),
    detailKeyType: document.getElementById('detail-key-type'),
    detailKeyValue: document.getElementById('detail-key-value'),
    stringCount: document.getElementById('string-count'),
    listCount: document.getElementById('list-count'),
    totalItems: document.getElementById('total-items'),
};

/**
 * Initialize the application
 */
async function init() {
    // Set up event listeners
    setupEventListeners();
    
    // Check connection
    await checkConnection();
    
    // Load initial data
    await refreshKeys();
    
    // Set up periodic refresh
    setInterval(checkConnection, 5000);
    setInterval(refreshStats, 10000);
}

/**
 * Set up event listeners
 */
function setupEventListeners() {
    // Console input
    elements.consoleInput.addEventListener('keydown', handleConsoleKeydown);
    
    // Clear console button
    elements.clearConsole.addEventListener('click', clearConsole);
    
    // Refresh keys button
    elements.refreshKeys.addEventListener('click', refreshKeys);
    
    // Command hints
    document.querySelectorAll('.hint-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            const cmd = btn.dataset.cmd;
            elements.consoleInput.value = cmd + ' ';
            elements.consoleInput.focus();
        });
    });
    
    // Benchmark tabs
    document.querySelectorAll('.tab-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
            btn.classList.add('active');
            
            const tabId = btn.dataset.tab;
            document.getElementById('benchmark-custom').style.display = tabId === 'custom' ? 'block' : 'none';
            document.getElementById('benchmark-comparison').style.display = tabId === 'comparison' ? 'block' : 'none';
        });
    });
    
    // Copy command button
    document.getElementById('copy-cmd').addEventListener('click', () => {
        navigator.clipboard.writeText('redis-benchmark -p 2000 -t set,get -n 100000 -q');
        const btn = document.getElementById('copy-cmd');
        btn.textContent = 'Copied!';
        setTimeout(() => btn.textContent = 'Copy', 2000);
    });
}

/**
 * Handle console input keydown events
 */
function handleConsoleKeydown(e) {
    if (e.key === 'Enter') {
        const command = elements.consoleInput.value.trim();
        if (command) {
            executeCommand(command);
            state.commandHistory.push(command);
            state.historyIndex = state.commandHistory.length;
            elements.consoleInput.value = '';
        }
    } else if (e.key === 'ArrowUp') {
        e.preventDefault();
        if (state.historyIndex > 0) {
            state.historyIndex--;
            elements.consoleInput.value = state.commandHistory[state.historyIndex];
        }
    } else if (e.key === 'ArrowDown') {
        e.preventDefault();
        if (state.historyIndex < state.commandHistory.length - 1) {
            state.historyIndex++;
            elements.consoleInput.value = state.commandHistory[state.historyIndex];
        } else {
            state.historyIndex = state.commandHistory.length;
            elements.consoleInput.value = '';
        }
    }
}

/**
 * Execute a Redis command
 */
async function executeCommand(command) {
    // Add command to output
    addConsoleEntry(command, null, 'pending');
    
    try {
        const response = await fetch(`${API_BASE}/api/exec`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ command }),
        });
        
        const result = await response.json();
        
        if (result.error) {
            updateLastConsoleEntry(result.error, 'error');
        } else {
            const type = result.type || 'string';
            // Handle both 'result' and 'value' field names
            let value = result.result !== undefined ? result.result : result.value;
            
            // Format arrays nicely
            if (type === 'array') {
                value = formatArrayResponse(result.raw || result.result);
            } else if (value === null || value === undefined) {
                value = '(nil)';
            }
            
            updateLastConsoleEntry(value, type);
        }
        
        // Refresh keys if command might have modified data
        const modifyingCommands = ['set', 'del', 'incr', 'decr', 'lpush', 'rpush', 'flushdb'];
        if (modifyingCommands.some(cmd => command.toLowerCase().startsWith(cmd))) {
            await refreshKeys();
        }
        
    } catch (error) {
        updateLastConsoleEntry(`Connection error: ${error.message}`, 'error');
    }
}

/**
 * Format RESP array response for display
 */
function formatArrayResponse(raw) {
    const lines = raw.split('\r\n');
    let result = [];
    let index = 1;
    
    for (let i = 1; i < lines.length; i++) {
        const line = lines[i];
        if (line.startsWith('$')) {
            // Bulk string - next line is the value
            i++;
            if (i < lines.length && lines[i]) {
                result.push(`${index}) "${lines[i]}"`);
                index++;
            }
        }
    }
    
    return result.length > 0 ? result.join('\n') : '(empty array)';
}

/**
 * Add an entry to the console output
 */
function addConsoleEntry(command, response, type) {
    // Remove welcome message if present
    const welcome = elements.consoleOutput.querySelector('.console-welcome');
    if (welcome) welcome.remove();
    
    const entry = document.createElement('div');
    entry.className = 'console-entry';
    entry.innerHTML = `
        <div class="console-cmd">
            <span class="prompt">raidriar&gt;</span>
            <span>${escapeHtml(command)}</span>
        </div>
        <div class="console-response type-${type}">${response !== null ? escapeHtml(String(response)) : '<span class="loading">Processing...</span>'}</div>
    `;
    
    elements.consoleOutput.appendChild(entry);
    elements.consoleOutput.scrollTop = elements.consoleOutput.scrollHeight;
}

/**
 * Update the last console entry with a response
 */
function updateLastConsoleEntry(response, type) {
    const entries = elements.consoleOutput.querySelectorAll('.console-entry');
    const lastEntry = entries[entries.length - 1];
    if (lastEntry) {
        const responseEl = lastEntry.querySelector('.console-response');
        responseEl.className = `console-response type-${type}`;
        responseEl.textContent = response;
    }
}

/**
 * Clear the console
 */
function clearConsole() {
    elements.consoleOutput.innerHTML = `
        <div class="console-welcome">
            <p>Console cleared</p>
            <p class="muted">Ready for new commands</p>
        </div>
    `;
}

/**
 * Check connection to the server
 */
async function checkConnection() {
    try {
        const response = await fetch(`${API_BASE}/api/stats`);
        const stats = await response.json();
        
        state.connected = true;
        elements.connectionStatus.classList.add('connected');
        elements.connectionStatus.classList.remove('disconnected');
        elements.connectionStatus.querySelector('.stat-label').textContent = 'Connected';
        
        // Use default ports if not provided
        if (elements.respPort) elements.respPort.textContent = `:${stats.port || 2000}`;
        if (elements.httpPort) elements.httpPort.textContent = `:${stats.http_port || 8080}`;
        
    } catch (error) {
        state.connected = false;
        elements.connectionStatus.classList.remove('connected');
        elements.connectionStatus.classList.add('disconnected');
        elements.connectionStatus.querySelector('.stat-label').textContent = 'Disconnected';
    }
}

/**
 * Refresh statistics
 */
async function refreshStats() {
    try {
        const response = await fetch(`${API_BASE}/api/stats`);
        const stats = await response.json();
        
        elements.stringCount.textContent = stats.string_keys;
        elements.listCount.textContent = stats.list_keys;
        elements.totalItems.textContent = stats.total_items;
        
    } catch (error) {
        console.error('Failed to refresh stats:', error);
    }
}

/**
 * Refresh keys list
 */
async function refreshKeys() {
    try {
        const response = await fetch(`${API_BASE}/api/keys`);
        const data = await response.json();
        
        // Handle both {keys: [...]} and direct array [...] formats
        const keys = Array.isArray(data) ? data : (data.keys || []);
        
        if (keys.length > 0) {
            renderKeysList(keys);
        } else {
            elements.keysList.innerHTML = `
                <div class="empty-state">
                    <span class="empty-icon">📦</span>
                    <p>No keys found</p>
                    <p class="muted">Start by adding some data</p>
                </div>
            `;
        }
        
        // Also refresh stats
        await refreshStats();
        
    } catch (error) {
        elements.keysList.innerHTML = `
            <div class="empty-state">
                <span class="empty-icon">⚠️</span>
                <p>Failed to load keys</p>
                <p class="muted">${error.message}</p>
            </div>
        `;
    }
}

/**
 * Render keys list
 */
function renderKeysList(keys) {
    elements.keysList.innerHTML = keys.map(key => `
        <div class="key-item" data-key="${escapeHtml(key.key)}" data-type="${key.type}">
            <span class="key-name">${escapeHtml(key.key)}</span>
            <span class="key-type type-${key.type}">${key.type}</span>
        </div>
    `).join('');
    
    // Add click handlers
    elements.keysList.querySelectorAll('.key-item').forEach(item => {
        item.addEventListener('click', () => selectKey(item.dataset.key, item.dataset.type));
    });
}

/**
 * Select a key and show its details
 */
async function selectKey(key, type) {
    // Update selection state
    elements.keysList.querySelectorAll('.key-item').forEach(item => {
        item.classList.toggle('selected', item.dataset.key === key);
    });
    
    state.selectedKey = key;
    
    // Show detail panel
    elements.keyDetail.style.display = 'block';
    elements.detailKeyName.textContent = key;
    elements.detailKeyType.textContent = type;
    
    // Fetch value
    try {
        if (type === 'string') {
            const response = await fetch(`${API_BASE}/api/exec`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ command: `GET ${key}` }),
            });
            const result = await response.json();
            elements.detailKeyValue.textContent = result.result || result.value || '(nil)';
        } else if (type === 'list') {
            const response = await fetch(`${API_BASE}/api/exec`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ command: `LRANGE ${key} 0 -1` }),
            });
            const result = await response.json();
            elements.detailKeyValue.textContent = formatArrayResponse(result.raw || result.result);
        }
    } catch (error) {
        elements.detailKeyValue.textContent = `Error: ${error.message}`;
    }
}

/**
 * Escape HTML special characters
 */
function escapeHtml(text) {
    const div = document.createElement('div');
    div.textContent = text;
    return div.innerHTML;
}

// Initialize when DOM is ready
document.addEventListener('DOMContentLoaded', init);

