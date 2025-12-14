#!/bin/bash

# setup_repo.sh
# Master setup script for Logel VM Agent & Dashboard

set -e

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${BLUE}Starting Logel Setup...${NC}"

# 1. Install System Dependencies
echo -e "${BLUE}[1/4] Installing system dependencies...${NC}"
if command -v apt-get &> /dev/null; then
    sudo apt-get update
    sudo apt-get install -y gcc make libmicrohttpd-dev libjansson-dev nodejs npm nginx
    echo -e "${GREEN}System dependencies installed.${NC}"
else
    echo "This script currently supports Debian/Ubuntu based systems for apt dependencies."
    echo "Please manually ensure you have: gcc, make, libmicrohttpd-dev, libjansson-dev, nodejs, npm, nginx"
fi

# 2. Build C Agent
echo -e "${BLUE}[2/4] Building C Agent...${NC}"
make clean
make build
echo -e "${GREEN}C Agent built successfully.${NC}"

# 3. Setup Dashboard
echo -e "${BLUE}[3/4] Setting up Dashboard...${NC}"
cd dashboard
if [ ! -d "node_modules" ]; then
    echo "Installing npm dependencies..."
    npm install
fi
# Build frontend if needed for production, though we use `vite` in dev/preview mostly
# npm run build 
cd ..
echo -e "${GREEN}Dashboard dependencies installed.${NC}"

# 4. Final Instructions
echo -e "${BLUE}[4/4] Setup Complete!${NC}"
echo ""
echo "To run the system:"
echo "1. Start the Agent:"
echo "   sudo ./build/vmagent"
echo ""
echo "2. Start the Dashboard (in a new terminal):"
echo "   cd dashboard"
echo "   npm run server"
echo ""
echo "3. Configure Nginx:"
echo "   Edit nginx.conf.example and copy to /etc/nginx/sites-available/logel"
echo "   Then link to sites-enabled and reload nginx."
echo ""
