# VM Agent Deployment Guide

This guide describes how to deploy the VM Agent and Dashboard to a fresh Linux VM (Ubuntu/Debian recommended).

## Quick Start

1.  **Transfer the Project**
    Copy this entire folder (`logel`) to your new VM. You can use `scp`, `rsync`, or git.
    ```bash
    scp -r logel user@your-new-vm:/home/user/
    ```

2.  **Run the Installer**
    SSH into your new VM, navigate to the folder, and run the setup script:
    ```bash
    cd logel
    chmod +x install_vm_agent.sh
    sudo ./install_vm_agent.sh
    ```

    This script will:
    *   Install necessary system packages (gcc, nodejs, etc.).
    *   Compile and install the C Agent (`vmagent`).
    *   Set up the Agent systemd service.
    *   Install Dashboard dependencies and build the frontend.
    *   Configure the Dashboard connection automatically.

3.  **Start the Dashboard**
    After installation, you can start the dashboard server:
    ```bash
    cd dashboard
    npm run server
    ```
    
    Or run it as a background service:
    ```bash
    sudo cp dashboard/logel-dashboard.service /etc/systemd/system/
    sudo systemctl enable --now logel-dashboard
    ```

4.  **Access**
    Open your browser and navigate to:
    `http://<YOUR_VM_IP>:2345`

## Manual Installation Steps

If you prefer to install manually or deploy to a non-Debian system:

### 1. Agent Setup
```bash
# Install dependencies
sudo apt-get install build-essential libmicrohttpd-dev libjansson-dev

# Build
make

# Install
sudo make install

# Configure
sudo ./config/generate_token.sh
sudo systemctl enable --now vmagent
```

### 2. Dashboard Setup
```bash
cd dashboard

# Install libs
npm install

# Config
cp .env.example .env
# Edit .env:
# 1. Set VMAGENT_TOKEN (from /etc/vmagent/token)
# 2. Set JWT_SECRET (any random string)

# Build
npm run build

# Run
npm run server
```

## Troubleshooting

*   **Agent not starting?** Check `sudo journalctl -u vmagent -f`
*   **Dashboard cannot connect?** Ensure `VMAGENT_TOKEN` in `dashboard/.env` matches `/etc/vmagent/token`.
*   **Port 2345 blocked?** Check your VM's firewall settings to allow traffic on port 2345.
