# VM Agent v1.0 - Deployment Guide

## Quick Start

The agent is built and ready. Follow these steps:

### 1. Clear any existing processes
```bash
sudo killall -9 vmagent 2>/dev/null
sudo fuser -k 9357/tcp 2>/dev/null
```

### 2. Run the agent
```bash
sudo ./build/vmagent
```

You should see:
```
VM Agent v1.0.0 starting...
[INFO] Running as privileged user
Permission mode: privileged
...
HTTP server started on 127.0.0.1:9357
VM Agent is running. Press Ctrl+C to stop.
```

### 3. Test endpoints (in another terminal)
```bash
cd /home/ipfs/logel
./test_agent.sh
```

Or manually:
```bash
TOKEN=$(sudo cat /etc/vmagent/token)

# Test health
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/health | jq .

# Test processes (top 5 by CPU)
curl -H "X-Auth-Token: $TOKEN" "http://127.0.0.1:9357/processes?sort=cpu&limit=5" | jq .

# Test system metrics
curl -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/system | jq .
```

## Troubleshooting

**Port already in use:**
```bash
sudo fuser -k 9357/tcp
```

**Check if running:**
```bash
ps aux | grep vmagent | grep -v grep
```

**View logs (if running with nohup):**
```bash
tail -f /tmp/vmagent.log
```

## Production Deployment

### Install as systemd service
```bash
sudo make install
sudo systemctl enable vmagent
sudo systemctl start vmagent
sudo systemctl status vmagent
```

### View logs
```bash
sudo journalctl -u vmagent -f
```

## Project Complete ✅

All features implemented:
- ✅ PID reuse protection
- ✅ CLOCK_MONOTONIC timestamps  
- ✅ Mutex-protected hash table
- ✅ Snapshot API for thread safety
- ✅ Rate-limited logging
- ✅ Privilege detection
- ✅ CPU% normalized (0-100%)
- ✅ Comprehensive test suite
- ✅ Production-ready build
