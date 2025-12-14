#!/bin/bash
# Logel Dashboard Setup Script

set -e

echo "=== Logel Dashboard API Setup ==="
echo

# Check if Node.js is installed
if ! command -v node &> /dev/null; then
    echo "❌ Node.js not found. Installing..."
    curl -fsSL https://deb.nodesource.com/setup_18.x | sudo -E bash -
    sudo apt-get install -y nodejs
fi

echo "✓ Node.js $(node --version)"
echo "✓ npm $(npm --version)"
echo

# Install dependencies
echo "Installing dependencies..."
cd /home/ipfs/logel/dashboard
npm install

echo "✓ Dependencies installed"
echo

# Setup .env
if [ ! -f .env ]; then
    echo "Creating .env file..."
    cp .env.example .env
    
    # Get VM agent token
    if [ -f /etc/vmagent/token ]; then
        VMAGENT_TOKEN=$(sudo cat /etc/vmagent/token)
        sed -i "s/your-vmagent-token-here/$VMAGENT_TOKEN/" .env
        echo "✓ VM Agent token configured"
    else
        echo "⚠ Warning: /etc/vmagent/token not found"
    fi
    
    # Generate JWT secret
    JWT_SECRET=$(openssl rand -hex 32)
    sed -i "s/your-random-secret-key-here/$JWT_SECRET/" .env
    echo "✓ JWT secret generated"
    
    echo
    echo "⚠ IMPORTANT: Edit /home/ipfs/logel/dashboard/.env and set:"
    echo "   - DASHBOARD_USER (default: admin)"
    echo "   - DASHBOARD_PASSWORD (default: changeme)"
    echo
else
    echo "✓ .env already exists"
fi

echo
echo "=== Setup Complete ==="
echo
echo "Next steps:"
echo "1. Edit credentials: nano /home/ipfs/logel/dashboard/.env"
echo "2. Start API: cd /home/ipfs/logel/dashboard && npm start"
echo "3. Or install as service: sudo cp logel-dashboard.service /etc/systemd/system/ && sudo systemctl start logel-dashboard"
