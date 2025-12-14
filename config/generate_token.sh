#!/bin/bash
# Generate authentication token for vmagent

set -e

TOKEN_FILE="/etc/vmagent/token"

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "Please run as root (sudo)"
    exit 1
fi

# Create directory if it doesn't exist
mkdir -p /etc/vmagent

# Generate random token
openssl rand -hex 32 > "$TOKEN_FILE"

# Set secure permissions
chmod 600 "$TOKEN_FILE"
chown root:root "$TOKEN_FILE"

echo "Token generated successfully at $TOKEN_FILE"
echo "Token content:"
cat "$TOKEN_FILE"
