// Generate mock data for development/testing
export function generateMockData() {
    const now = Date.now();
    const cpuCores = 4;

    return {
        success: true,
        data: {
            health: {
                status: 'healthy',
                version: '1.0.0',
                agent_rss_kb: Math.floor(2048 + Math.random() * 512),
                sample_interval_sec: 5,
                permission_mode: 'privileged',
                system_sample_count: Math.floor(Math.random() * 1000),
            },
            system: {
                hostname: 'dev-vm-001',
                kernel_version: '5.15.0-91-generic',
                os_version: 'Ubuntu 22.04.3 LTS',
                uptime_sec: Math.floor(now / 1000) % 86400,
                data: {
                    cpu_total: {
                        user_pct: 15 + Math.random() * 20,
                        system_pct: 5 + Math.random() * 10,
                        idle_pct: 60 + Math.random() * 20,
                        iowait_pct: Math.random() * 5,
                        steal_pct: Math.random() * 2,
                    },
                    cpu_cores: Array.from({ length: cpuCores }, (_, i) => ({
                        core_id: i,
                        user_pct: 10 + Math.random() * 30,
                        system_pct: 5 + Math.random() * 15,
                        idle_pct: 50 + Math.random() * 40,
                    })),
                    memory: {
                        total_kb: 16777216,
                        available_kb: 8388608 + Math.floor(Math.random() * 4194304),
                        used_kb: 6291456 + Math.floor(Math.random() * 2097152),
                        buffers_kb: 524288 + Math.floor(Math.random() * 262144),
                        cached_kb: 2097152 + Math.floor(Math.random() * 1048576),
                    },
                    swap: {
                        total_kb: 4194304,
                        free_kb: 3145728 + Math.floor(Math.random() * 1048576),
                        used_kb: 1048576 - Math.floor(Math.random() * 524288),
                    },
                    load_average: {
                        load_1m: 1.5 + Math.random() * 2,
                        load_5m: 1.2 + Math.random() * 1.5,
                        load_15m: 1.0 + Math.random() * 1,
                    },
                },
            },
            processes: {
                count: 150 + Math.floor(Math.random() * 50),
                data: Array.from({ length: 20 }, (_, i) => ({
                    pid: 1000 + i,
                    name: ['node', 'python3', 'nginx', 'postgres', 'redis', 'docker'][Math.floor(Math.random() * 6)],
                    cmdline: `/usr/bin/process-${i} --config /etc/config.conf`,
                    cpu_pct: Math.random() * 25,
                    rss_kb: 10240 + Math.floor(Math.random() * 102400),
                    vsize_kb: 51200 + Math.floor(Math.random() * 512000),
                    threads: 1 + Math.floor(Math.random() * 10),
                    uid: 1000,
                    gid: 1000,
                    state: ['R', 'S', 'S', 'S', 'S'][Math.floor(Math.random() * 5)],
                })),
            },
        },
        timestamp: new Date().toISOString(),
    };
}

// Generate mock history (60 samples)
export function generateMockHistory() {
    const history = [];
    const now = Date.now();

    for (let i = 59; i >= 0; i--) {
        const timestamp = new Date(now - i * 5000).toISOString();
        const data = generateMockData();
        history.push({
            timestamp,
            data: data.data,
        });
    }

    return history;
}

export default { generateMockData, generateMockHistory };
