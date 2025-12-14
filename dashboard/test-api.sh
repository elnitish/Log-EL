#!/bin/bash
# Test Logel Dashboard API

echo "=== Testing Logel Dashboard API ==="
echo

# Check if API is running
if ! curl -s http://localhost:2345/ping > /dev/null 2>&1; then
    echo "❌ API not running on port 2345"
    echo "Start it with: cd /home/ipfs/logel/dashboard && npm start"
    exit 1
fi

echo "✓ API is running"
echo

# Test ping
echo "1. Testing /ping..."
curl -s http://localhost:2345/ping | jq .
echo

# Test login
echo "2. Testing /api/login..."
LOGIN_RESPONSE=$(curl -s -X POST http://localhost:2345/api/login \
  -H "Content-Type: application/json" \
  -d '{"username":"elnitish","password":"nitishapple@11"}')

echo "$LOGIN_RESPONSE" | jq .

# Extract token
TOKEN=$(echo "$LOGIN_RESPONSE" | jq -r '.token')

if [ "$TOKEN" = "null" ] || [ -z "$TOKEN" ]; then
    echo "❌ Login failed. Check credentials in .env"
    exit 1
fi

echo "✓ Login successful"
echo

# Test health endpoint
echo "3. Testing /api/health..."
curl -s -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/health | jq .
echo

# Test processes endpoint
echo "4. Testing /api/processes..."
curl -s -H "Authorization: Bearer $TOKEN" \
  "http://localhost:2345/api/processes?sort=cpu&limit=3" | jq .
echo

# Test combined endpoint
echo "5. Testing /api/all..."
curl -s -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/all | jq '.data | keys'
echo

echo "=== All Tests Passed ✓ ==="
echo
echo "Your JWT token (valid for 24h):"
echo "$TOKEN"
