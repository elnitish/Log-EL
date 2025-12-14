#!/bin/bash

# Logel VM Agent & Dashboard Installer
# Run this script on your new VM to set up the environment.

set -e

echo "============================================"
echo "   Logel VM Agent & Dashboard Installer"
echo "============================================"
echo

# 1. Check for sudo
if [ "$EUID" -ne 0 ]; then
  echo "Please run as root or with sudo:"
  echo "  sudo ./install_vm_agent.sh"
  exit 1
fi

USER_HOME=$(eval echo ~${SUDO_USER})
PROJECT_DIR=$(pwd)

echo "[+] Detected user: ${SUDO_USER}"
echo "[+] Project directory: ${PROJECT_DIR}"
echo

# 2. Install System Dependencies
echo "[1/5] Installing system dependencies..."
apt-get update -qq
apt-get install -y build-essential libmicrohttpd-dev libjansson-dev curl git jq

# Install Node.js if not present
if ! command -v node &> /dev/null; then
    echo "    - Installing Node.js..."
    curl -fsSL https://deb.nodesource.com/setup_18.x | bash -
    apt-get install -y nodejs
else
    echo "    - Node.js $(node --version) is already installed."
fi
echo "    Done."
echo

# 3. Build & Install C Agent
echo "[2/5] Building and Installing VM Agent..."
make clean
make
make install

# Generate token if not exists
if [ ! -f /etc/vmagent/token ]; then
    echo "    - Generating secure token..."
    ./config/generate_token.sh
else
    echo "    - Token already exists."
fi

# Copy config if not exists
if [ ! -f /etc/vmagent/config.yaml ]; then
    echo "    - Copying default config..."
    cp etc/vmagent/config.yaml.example /etc/vmagent/config.yaml
fi

# Enable Service
echo "    - Enabling systemd service..."
cp systemd/vmagent.service /etc/systemd/system/
systemctl daemon-reload
systemctl enable vmagent
systemctl restart vmagent
echo "    Done. Agent is running."
echo

# 4. Setup Dashboard
echo "[3/5] Setting up Dashboard..."
cd dashboard

# Install dependencies
echo "    - Installing npm packages..."
npm install

# Setup .env
if [ ! -f .env ]; then
    echo "    - Configuring .env..."
    cp .env.example .env
    
    # Inject VM Agent Token
    TOKEN=$(cat /etc/vmagent/token)
    sed -i "s/your-vmagent-token-here/$TOKEN/" .env
    
    # Generate JWT Secret
    JWT=$(openssl rand -hex 32)
    sed -i "s/your-random-secret-key-here/$JWT/" .env
    
    echo "    - Generated .env with auto-detected token."
fi
echo "    Done."
echo

# 5. Build Dashboard Frontend
echo "[4/5] Building Dashboard Frontend..."
npm run build
echo "    Done."
echo

# 6. Final Instructions
echo "============================================"
echo "   Installation Complete! ✅"
echo "============================================"
echo
echo "To start the dashboard manually:"
echo "  cd ${PROJECT_DIR}/dashboard"
echo "  npm run server"
echo
echo "To run dashboard as a service:"
echo "  sudo cp ${PROJECT_DIR}/dashboard/logel-dashboard.service /etc/systemd/system/"
echo "  sudo systemctl daemon-reload"
echo "  sudo systemctl enable logel-dashboard"
echo "  sudo systemctl start logel-dashboard"
echo
echo "Access the dashboard at: http://<YOUR_VM_IP>:2345"
echo "Default credentials are in: ${PROJECT_DIR}/dashboard/.env"
echo
