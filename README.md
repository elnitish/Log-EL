# VM Agent v1.0

Production-grade C-based VM metrics agent that collects and serves Linux system metrics via HTTP API.

## Features

- **Lightweight**: Single binary, minimal dependencies
- **Secure**: Loopback-only binding by default, token authentication
- **Efficient**: Pre-allocated ring buffers, no dynamic allocation in hot paths
- **Reliable**: Comprehensive error handling, graceful shutdown
- **Observable**: Real-time system metrics with configurable history

## Architecture

```
┌─────────────┐
│   Client    │
└──────┬──────┘
       │ HTTP GET /system
       │ X-Auth-Token: xxx
       ▼
┌─────────────────────────────────────┐
│        HTTP Server (libmicrohttpd)  │
│         127.0.0.1:9357              │
└──────┬──────────────────────────────┘
       │
       ▼
┌─────────────────────────────────────┐
│      Ring Buffers (12 samples)      │
│   ┌──────────┐   ┌──────────┐      │
│   │  System  │   │ Process  │      │
│   │ Metrics  │   │ Metrics  │      │
│   └──────────┘   └──────────┘      │
└──────▲──────────────────────────────┘
       │
       │ Every 5s
       │
┌──────┴──────────────────────────────┐
│      Sampling Thread                │
│  ┌────────────┐  ┌──────────────┐  │
│  │   System   │  │  Processes   │  │
│  │ Collector  │  │  Collector   │  │
│  └─────┬──────┘  └──────┬───────┘  │
└────────┼─────────────────┼──────────┘
         │                 │
         ▼                 ▼
    /proc/stat        /proc/[pid]/
    /proc/meminfo     (stub in v1.0)
    /proc/loadavg
    /proc/uptime
```

## Quick Start (The Easy Way)

Get up and running in minutes with the automated setup script.

```bash
# 1. Clone the repository
git clone <your-repo-url>
cd logel

# 2. Run the master setup script
# This will install dependencies, build the agent, and set up the dashboard.
chmod +x setup_repo.sh
./setup_repo.sh

# 3. Follow the on-screen instructions to start the agent and dashboard!
```

## Requirements

### System Dependencies

- **OS**: Linux x86_64 (Ubuntu 22.04 or similar)
- **Compiler**: GCC 9.0+
- **Libraries**:
  - `libmicrohttpd` - HTTP server
  - `libjansson` - JSON encoding
  - `pthread` - Threading support
  - `nodejs` & `npm` - For the dashboard

### Manual Installation (If you prefer not to use the script)

#### 1. Install Dependencies
```bash
sudo apt-get update
sudo apt-get install -y build-essential libmicrohttpd-dev libjansson-dev nodejs npm nginx
```

## Building

### Production Build

```bash
make clean && make
```

Compiles with optimizations and security hardening:
- `-O2` - Optimization level 2
- `-fstack-protector-strong` - Stack protection
- `-D_FORTIFY_SOURCE=2` - Buffer overflow detection

### Debug Build (with ASAN/UBSAN)

```bash
make debug
```

Compiles with sanitizers for development and CI:
- Address Sanitizer (ASAN)
- Undefined Behavior Sanitizer (UBSAN)
- Debug symbols (`-g`)

### Running Tests

```bash
make test
```

Runs unit tests for:
- `/proc` file parsers (CPU, memory, loadavg, uptime)
- Ring buffer operations (wraparound, thread safety)

## Installation

### 1. Build and Install Binary

```bash
make clean && make
sudo make install
```

This installs `vmagent` to `/usr/local/bin/vmagent`.

### 2. Generate Authentication Token

```bash
sudo chmod +x config/generate_token.sh
sudo ./config/generate_token.sh
```

Creates `/etc/vmagent/token` with secure permissions (chmod 600).

### 3. Copy Configuration

```bash
sudo cp config/vmagent.yaml.example /etc/vmagent/config.yaml
```

Edit `/etc/vmagent/config.yaml` if needed:

```yaml
bind_address: "127.0.0.1"
port: 9357
token_file: "/etc/vmagent/token"
sample_interval_sec: 5
history_size: 12
top_processes: 20
```

### 4. Install Systemd Service (Optional)

```bash
sudo cp systemd/vmagent.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable vmagent
sudo systemctl start vmagent
```

Check status:

```bash
sudo systemctl status vmagent
sudo journalctl -u vmagent -f
```

## Running

### Foreground (for testing)

```bash
sudo vmagent
# Or with custom config:
sudo vmagent /path/to/config.yaml
```

Press `Ctrl+C` to stop gracefully.

### Background (systemd)

```bash
sudo systemctl start vmagent
```

## API Documentation

All endpoints require the `X-Auth-Token` header with the token from `/etc/vmagent/token`.

### Authentication

```bash
# Load token
TOKEN=$(sudo cat /etc/vmagent/token)

# Use in requests
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/health
```

### Endpoints

#### `GET /health`

Health check endpoint showing agent status.

**Example:**

```bash
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/health
```

**Response:**

```json
{
  "status": "healthy",
  "uptime_seconds": 123,
  "memory_kb": 4096,
  "system_samples": 12
}
```

#### `GET /system`

Returns the latest system metrics sample.

**Example:**

```bash
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/system
```

**Response:**

```json
{
  "timestamp": 1702234567,
  "cpu_total": {
    "user": 12345,
    "nice": 0,
    "system": 5678,
    "idle": 98765,
    "iowait": 123,
    "irq": 0,
    "softirq": 45,
    "steal": 0
  },
  "cpu_cores": [
    {
      "core": 0,
      "user": 3000,
      "system": 1400,
      "idle": 24000,
      ...
    },
    ...
  ],
  "memory": {
    "total_kb": 16384000,
    "free_kb": 8192000,
    "available_kb": 12288000,
    "buffers_kb": 512000,
    "cached_kb": 4096000
  },
  "swap": {
    "total_kb": 4194304,
    "free_kb": 4194304
  },
  "loadavg": {
    "1min": 0.5,
    "5min": 0.3,
    "15min": 0.2
  },
  "uptime_seconds": 86400.5,
  "num_processes": 234,
  "hostname": "my-vm",
  "kernel_version": "5.15.0-91-generic"
}
```

#### `GET /system?history=true`

Returns all samples in the ring buffer (last 12 by default).

**Example:**

```bash
curl -H "X-Auth-Token: $TOKEN" "http://127.0.0.1:9357/system?history=true"
```

**Response:**

```json
{
  "samples": [
    { /* sample 1 (oldest) */ },
    { /* sample 2 */ },
    ...
    { /* sample 12 (newest) */ }
  ],
  "count": 12
}
```

#### `GET /processes`

Returns process list (stub in v1.0).

**Example:**

```bash
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/processes
```

**Response:**

```json
{
  "processes": [
    {
      "pid": 1,
      "name": "systemd",
      "cpu_percent": 0.1,
      "mem_kb": 8192
    },
    ...
  ],
  "count": 3,
  "note": "Stub implementation - full process collector in v1.1"
}
```

#### `GET /processes/:pid`

Returns metrics for a specific process (stub in v1.0).

**Example:**

```bash
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/processes/1234
```

**Response:**

```json
{
  "pid": 1234,
  "name": "stub_process",
  "cpu_percent": 0.0,
  "mem_kb": 0,
  "note": "Stub implementation - full process collector in v1.1"
}
```

### Error Responses

#### 401 Unauthorized

Missing or invalid `X-Auth-Token` header.

```json
{
  "error": "Unauthorized"
}
```

#### 404 Not Found

Unknown endpoint.

```json
{
  "error": "Not found"
}
```

#### 405 Method Not Allowed

Non-GET request.

```json
{
  "error": "Method not allowed"
}
```

## Security

### Default Configuration

- **Bind Address**: `127.0.0.1` (loopback only, not accessible from network)
- **Authentication**: Required `X-Auth-Token` header
- **Token File**: `/etc/vmagent/token` with `chmod 600` (root only)

### Security Hardening

1. **Token Generation**: Use cryptographically secure random tokens (32 bytes hex)
2. **File Permissions**: Token file must be readable only by root
3. **Network Isolation**: Default loopback binding prevents external access
4. **Systemd Hardening**: Service unit includes `NoNewPrivileges`, `PrivateTmp`, `ProtectSystem`

### External Access (Not Recommended)

If you must expose the agent externally:

1. **Use TLS**: Place behind nginx/haproxy with TLS termination
2. **Firewall**: Restrict access to specific IPs
3. **Rate Limiting**: Implement rate limiting at reverse proxy
4. **Monitoring**: Log all access attempts

Example nginx config:

```nginx
server {
    listen 443 ssl;
    server_name metrics.example.com;
    
    ssl_certificate /path/to/cert.pem;
    ssl_certificate_key /path/to/key.pem;
    
    location / {
        proxy_pass http://127.0.0.1:9357;
        proxy_set_header X-Auth-Token $http_x_auth_token;
        
        # Rate limiting
        limit_req zone=metrics burst=10;
    }
}
```

## Development

### Static Analysis

```bash
# cppcheck
cppcheck --enable=all --suppress=missingIncludeSystem src/

# clang-tidy
clang-tidy src/*.c -- -Iinclude
```

### Memory Leak Detection

```bash
# Build with debug symbols
make debug

# Run under valgrind
sudo valgrind --leak-check=full --show-leak-kinds=all ./build/vmagent
```

### Code Coverage

```bash
# Compile with coverage flags
gcc -fprofile-arcs -ftest-coverage -Iinclude src/*.c -o build/vmagent -lmicrohttpd -ljansson -lpthread

# Run tests
make test

# Generate coverage report
gcov src/*.c
lcov --capture --directory . --output-file coverage.info
genhtml coverage.info --output-directory coverage_html
```

## Troubleshooting

### Agent won't start

**Error**: `Failed to load authentication token`

**Solution**: Generate token file:

```bash
sudo ./config/generate_token.sh
```

**Error**: `Failed to start HTTP server on 127.0.0.1:9357`

**Solution**: Check if port is already in use:

```bash
sudo netstat -tlnp | grep 9357
```

### No metrics returned

**Error**: `No samples available`

**Solution**: Wait for first sample (5 seconds by default) or check logs:

```bash
sudo journalctl -u vmagent -n 50
```

### Permission denied reading /proc files

**Solution**: Run as root (required for some /proc files):

```bash
sudo vmagent
```

## Roadmap

### v1.0 (Current)

- ✅ System metrics collector (CPU, memory, loadavg, uptime, swap, processes count)
- ✅ HTTP API with JSON responses
- ✅ Token authentication
- ✅ Ring buffer for sample history
- ✅ Process collector stub

### v1.1 (Planned)

- [ ] Full process collector (top N by CPU/memory)
- [ ] Server-Sent Events (SSE) for streaming
- [ ] Process filtering and sorting
- [ ] Disk I/O metrics
- [ ] Network interface metrics

### v1.2 (Future)

- [ ] Prometheus exporter format
- [ ] Custom metric plugins
- [ ] Alerting thresholds
- [ ] Historical data export

## License

MIT License - see LICENSE file for details.

## Contributing

Contributions welcome! Please:

1. Run tests: `make test`
2. Check with static analyzers: `cppcheck`, `clang-tidy`
3. Build with sanitizers: `make debug`
4. Follow existing code style

## Support

For issues, questions, or contributions:

- GitHub Issues: https://github.com/yourusername/vmagent/issues
- Documentation: This README
- Examples: See `tests/` directory
