#!/bin/bash
# VM Agent Test Script

echo "=== VM Agent v1.0 Test Script ==="
echo

# Get token
TOKEN=$(sudo cat /etc/vmagent/token 2>/dev/null)
if [ -z "$TOKEN" ]; then
    echo "❌ Error: Token not found at /etc/vmagent/token"
    exit 1
fi

echo "✓ Token loaded"
echo

# Test /health
echo "Testing /health endpoint..."
HEALTH=$(curl -s -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/health)
if [ $? -eq 0 ] && [ ! -z "$HEALTH" ]; then
    echo "✓ /health response:"
    echo "$HEALTH" | jq .
else
    echo "❌ /health failed"
fi
echo

# Test /processes
echo "Testing /processes endpoint (top 5 by CPU)..."
PROCS=$(curl -s -H "X-Auth-Token: $TOKEN" "http://127.0.0.1:9357/processes?sort=cpu&limit=5")
if [ $? -eq 0 ] && [ ! -z "$PROCS" ]; then
    echo "✓ /processes response:"
    echo "$PROCS" | jq .
else
    echo "❌ /processes failed"
fi
echo

# Test /system
echo "Testing /system endpoint..."
SYSTEM=$(curl -s -H "X-Auth-Token: $TOKEN" http://127.0.0.1:9357/system)
if [ $? -eq 0 ] && [ ! -z "$SYSTEM" ]; then
    echo "✓ /system response (truncated):"
    echo "$SYSTEM" | jq '{timestamp, data: {cpu_total: .data.cpu_total | {user_pct, system_pct, idle_pct}, memory: .data.memory | {total_kb, used_kb, available_kb}}}'
else
    echo "❌ /system failed"
fi
echo

echo "=== Test Complete ==="
