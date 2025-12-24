/**
 * Raidriar Dashboard - Benchmark Module
 * Performance testing and visualization
 */

// Use API_BASE from app.js or define if not available
const BENCHMARK_API_BASE = (typeof API_BASE !== 'undefined') ? API_BASE : 'http://localhost:8080';

// DOM Elements - initialized after DOM is ready
let benchElements = {};

// Benchmark history for charting
let benchmarkHistory = [];

/**
 * Initialize benchmark module
 */
function initBenchmark() {
    // Get DOM elements after DOM is ready
    benchElements = {
        operation: document.getElementById('bench-operation'),
        iterations: document.getElementById('bench-iterations'),
        payload: document.getElementById('bench-payload'),
        runBtn: document.getElementById('run-benchmark'),
        resultOps: document.getElementById('result-ops'),
        resultAvg: document.getElementById('result-avg'),
        resultP50: document.getElementById('result-p50'),
        resultP95: document.getElementById('result-p95'),
        resultP99: document.getElementById('result-p99'),
        chart: document.getElementById('benchmark-chart'),
        // Comparison elements
        runComparisonBtn: document.getElementById('run-comparison'),
    };
    
    // Check if button exists before adding listener
    if (benchElements.runBtn) {
        benchElements.runBtn.addEventListener('click', runBenchmark);
        console.log('Benchmark module initialized');
    } else {
        console.error('Run benchmark button not found!');
    }
    
    // Comparison benchmark button
    if (benchElements.runComparisonBtn) {
        benchElements.runComparisonBtn.addEventListener('click', runComparisonBenchmark);
        console.log('Comparison benchmark initialized');
    }
}

/**
 * Run benchmark
 */
async function runBenchmark() {
    console.log('Running benchmark...');
    
    const btnText = benchElements.runBtn.querySelector('.btn-text');
    const btnSpinner = benchElements.runBtn.querySelector('.btn-spinner');
    
    // Disable button and show spinner
    benchElements.runBtn.disabled = true;
    if (btnText) btnText.textContent = 'Running...';
    if (btnSpinner) btnSpinner.style.display = 'inline-block';
    
    // Reset results
    resetResults();
    
    try {
        const config = {
            operation: benchElements.operation.value,
            iterations: parseInt(benchElements.iterations.value),
            payload_size: parseInt(benchElements.payload.value),
        };
        
        console.log('Benchmark config:', config);
        
        const response = await fetch(`${BENCHMARK_API_BASE}/api/benchmark`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(config),
        });
        
        console.log('Response status:', response.status);
        
        const result = await response.json();
        console.log('Benchmark result:', result);
        
        if (result.error) {
            throw new Error(result.error);
        }
        
        displayResults(result);
        
        // Add to history
        benchmarkHistory.push({
            timestamp: new Date(),
            ...result
        });
        
        // Limit history to last 10 runs
        if (benchmarkHistory.length > 10) {
            benchmarkHistory.shift();
        }
        
    } catch (error) {
        console.error('Benchmark failed:', error);
        benchElements.resultOps.textContent = 'Error';
        benchElements.resultOps.style.color = 'var(--accent-error)';
    } finally {
        benchElements.runBtn.disabled = false;
        if (btnText) btnText.textContent = 'Run Benchmark';
        if (btnSpinner) btnSpinner.style.display = 'none';
    }
}

/**
 * Reset results display
 */
function resetResults() {
    const elements = [
        benchElements.resultOps,
        benchElements.resultAvg,
        benchElements.resultP50,
        benchElements.resultP95,
        benchElements.resultP99,
    ];
    
    elements.forEach(el => {
        if (el) {
            el.textContent = '...';
            el.style.color = '';
        }
    });
}

/**
 * Display benchmark results
 */
function displayResults(result) {
    // Format ops/sec with thousands separator
    const opsFormatted = formatNumber(Math.round(result.ops_per_sec));
    
    // Handle both flat (avg_latency_us) and nested (latency_us.avg) formats
    const avgLatency = result.avg_latency_us || (result.latency_us && result.latency_us.avg) || 0;
    const p50Latency = result.p50_latency_us || (result.latency_us && result.latency_us.p50) || 0;
    const p95Latency = result.p95_latency_us || (result.latency_us && result.latency_us.p95) || 0;
    const p99Latency = result.p99_latency_us || (result.latency_us && result.latency_us.p99) || 0;
    
    if (benchElements.resultOps) benchElements.resultOps.textContent = opsFormatted;
    if (benchElements.resultAvg) benchElements.resultAvg.textContent = formatLatency(avgLatency);
    if (benchElements.resultP50) benchElements.resultP50.textContent = formatLatency(p50Latency);
    if (benchElements.resultP95) benchElements.resultP95.textContent = formatLatency(p95Latency);
    if (benchElements.resultP99) benchElements.resultP99.textContent = formatLatency(p99Latency);
    
    // Color code based on performance
    if (benchElements.resultOps) colorCodeResult(benchElements.resultOps, result.ops_per_sec, 100000, 50000);
    if (benchElements.resultP99) colorCodeResult(benchElements.resultP99, -p99Latency, -100, -500);
}

/**
 * Format number with thousands separator
 */
function formatNumber(num) {
    return num.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ',');
}

/**
 * Format latency value
 */
function formatLatency(us) {
    if (us < 1) {
        return `${(us * 1000).toFixed(1)}ns`;
    } else if (us < 1000) {
        return `${us.toFixed(1)}`;
    } else {
        return `${(us / 1000).toFixed(2)}ms`;
    }
}

/**
 * Color code a result based on thresholds
 */
function colorCodeResult(element, value, goodThreshold, badThreshold) {
    if (value >= goodThreshold) {
        element.style.color = 'var(--accent-primary)';
    } else if (value >= badThreshold) {
        element.style.color = 'var(--accent-warning)';
    } else {
        element.style.color = 'var(--accent-error)';
    }
}

/**
 * Simple bar chart for latency distribution
 * (Canvas-based, no external dependencies)
 */
function drawLatencyChart(latencies) {
    const canvas = document.getElementById('latency-chart');
    if (!canvas) return;
    
    benchElements.chart.style.display = 'block';
    
    const ctx = canvas.getContext('2d');
    const width = canvas.width = canvas.parentElement.offsetWidth;
    const height = canvas.height = 100;
    
    // Clear canvas
    ctx.fillStyle = '#1a1a24';
    ctx.fillRect(0, 0, width, height);
    
    // Draw bars
    const barWidth = width / latencies.length;
    const maxLatency = Math.max(...latencies);
    
    latencies.forEach((latency, i) => {
        const barHeight = (latency / maxLatency) * (height - 20);
        const x = i * barWidth;
        const y = height - barHeight - 10;
        
        // Color based on latency
        if (latency < maxLatency * 0.5) {
            ctx.fillStyle = '#00ff88';
        } else if (latency < maxLatency * 0.8) {
            ctx.fillStyle = '#ffaa00';
        } else {
            ctx.fillStyle = '#ff4466';
        }
        
        ctx.fillRect(x, y, barWidth - 1, barHeight);
    });
}

/**
 * Compare with redis-benchmark results
 */
function updateComparison(operation, opsPerSec) {
    const raidriarCell = document.getElementById(`cmp-raidriar-${operation.toLowerCase()}`);
    if (raidriarCell) {
        raidriarCell.textContent = `~${formatNumber(Math.round(opsPerSec))}`;
    }
}

/**
 * Run comparison benchmark (SET, GET, INCR, LPUSH)
 */
async function runComparisonBenchmark() {
    const btn = benchElements.runComparisonBtn;
    const btnText = btn.querySelector('.btn-text');
    const btnSpinner = btn.querySelector('.btn-spinner');
    
    // Disable button and show spinner
    btn.disabled = true;
    btnText.textContent = 'Running...';
    btnSpinner.style.display = 'inline-block';
    
    // Reset results
    const operations = ['set', 'get', 'incr', 'lpush'];
    const redisReference = {
        set: 222000,
        get: 222000,
        incr: 220000,
        lpush: 215000
    };
    
    operations.forEach(op => {
        const cell = document.getElementById(`cmp-raidriar-${op}`);
        const ratioCell = document.getElementById(`cmp-ratio-${op}`);
        if (cell) cell.textContent = '...';
        if (ratioCell) ratioCell.textContent = '...';
    });
    
    try {
        // Run benchmarks for each operation
        for (const operation of operations) {
            const config = {
                operation: operation,
                iterations: 10000,
                payload_size: 100,
            };
            
            console.log(`Running ${operation} benchmark...`);
            
            const response = await fetch(`${BENCHMARK_API_BASE}/api/benchmark`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(config),
            });
            
            const result = await response.json();
            
            if (result.error) {
                throw new Error(result.error);
            }
            
            // Update the table
            const opsPerSec = Math.round(result.ops_per_sec);
            const cell = document.getElementById(`cmp-raidriar-${operation}`);
            const ratioCell = document.getElementById(`cmp-ratio-${operation}`);
            
            if (cell) {
                cell.textContent = formatNumber(opsPerSec);
                cell.style.color = 'var(--accent-primary)';
            }
            
            if (ratioCell) {
                const ratio = Math.round((opsPerSec / redisReference[operation]) * 100);
                ratioCell.textContent = `${ratio}%`;
                
                // Color code ratio
                if (ratio >= 90) {
                    ratioCell.style.color = 'var(--accent-primary)';
                } else if (ratio >= 70) {
                    ratioCell.style.color = 'var(--accent-warning)';
                } else {
                    ratioCell.style.color = 'var(--accent-error)';
                }
            }
        }
        
        console.log('Comparison benchmark complete!');
        
    } catch (error) {
        console.error('Comparison benchmark failed:', error);
        operations.forEach(op => {
            const cell = document.getElementById(`cmp-raidriar-${op}`);
            if (cell) {
                cell.textContent = 'Error';
                cell.style.color = 'var(--accent-error)';
            }
        });
    } finally {
        btn.disabled = false;
        btnText.textContent = 'Run Comparison Benchmark';
        btnSpinner.style.display = 'none';
    }
}

// Initialize when DOM is ready
document.addEventListener('DOMContentLoaded', initBenchmark);

// Export for use in other modules
window.BenchmarkModule = {
    runBenchmark,
    benchmarkHistory,
};
