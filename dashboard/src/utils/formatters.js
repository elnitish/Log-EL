// Format bytes (KB) to human-readable format
export function formatBytes(kb) {
    if (!kb || kb === 0) return '0 B';

    const bytes = kb * 1024;
    const sizes = ['B', 'KB', 'MB', 'GB', 'TB'];
    const i = Math.floor(Math.log(bytes) / Math.log(1024));

    return `${(bytes / Math.pow(1024, i)).toFixed(2)} ${sizes[i]}`;
}

// Format uptime in seconds to human-readable format
export function formatUptime(seconds) {
    if (!seconds || seconds === 0) return '0s';

    const days = Math.floor(seconds / 86400);
    const hours = Math.floor((seconds % 86400) / 3600);
    const minutes = Math.floor((seconds % 3600) / 60);
    const secs = Math.floor(seconds % 60);

    const parts = [];
    if (days > 0) parts.push(`${days}d`);
    if (hours > 0) parts.push(`${hours}h`);
    if (minutes > 0) parts.push(`${minutes}m`);
    if (secs > 0 || parts.length === 0) parts.push(`${secs}s`);

    return parts.join(' ');
}

// Format percentage with 1 decimal place
export function formatPercent(value) {
    if (value === null || value === undefined) return '0.0%';
    return `${value.toFixed(1)}%`;
}

// Format timestamp to readable format
export function formatTimestamp(iso) {
    if (!iso) return 'N/A';

    const date = new Date(iso);
    return date.toLocaleString('en-US', {
        month: 'short',
        day: 'numeric',
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit',
    });
}

// Format relative time (e.g., "5 seconds ago")
export function formatRelativeTime(iso) {
    if (!iso) return 'N/A';

    const date = new Date(iso);
    const now = new Date();
    const diffMs = now - date;
    const diffSecs = Math.floor(diffMs / 1000);

    if (diffSecs < 60) return `${diffSecs}s ago`;
    if (diffSecs < 3600) return `${Math.floor(diffSecs / 60)}m ago`;
    if (diffSecs < 86400) return `${Math.floor(diffSecs / 3600)}h ago`;
    return `${Math.floor(diffSecs / 86400)}d ago`;
}

// Format number with commas
export function formatNumber(num) {
    if (num === null || num === undefined) return '0';
    return num.toLocaleString('en-US');
}

// Get color for CPU usage
export function getCPUColor(percent) {
    if (percent < 50) return '#a855f7'; // purple-500
    if (percent < 75) return '#f59e0b'; // amber-500
    return '#ef4444'; // red-500
}

// Get color for memory usage
export function getMemoryColor(percent) {
    if (percent < 60) return '#a855f7'; // purple-500
    if (percent < 80) return '#f59e0b'; // amber-500
    return '#ef4444'; // red-500
}

// Truncate string with ellipsis
export function truncate(str, maxLength = 50) {
    if (!str) return '';
    if (str.length <= maxLength) return str;
    return str.substring(0, maxLength - 3) + '...';
}

// Parse process state to human-readable
export function formatProcessState(state) {
    const states = {
        'R': 'Running',
        'S': 'Sleeping',
        'D': 'Disk Sleep',
        'Z': 'Zombie',
        'T': 'Stopped',
        't': 'Tracing',
        'W': 'Paging',
        'X': 'Dead',
        'x': 'Dead',
        'K': 'Wakekill',
        'P': 'Parked',
    };

    return states[state] || state;
}
