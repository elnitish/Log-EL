# Dashboard Access Guide

## ✅ Dashboard is Live!

Your VM monitoring dashboard is now accessible via HTTPS:

**🌐 Public URL**: https://ipfs.safebox.cfd/logel/

**🔐 Login Credentials**: Check your `.env` file
```bash
cat /home/ipfs/logel/dashboard/.env | grep DASHBOARD
```

## Server Management

### Check if Server is Running
```bash
ps aux | grep "node server.cjs" | grep -v grep
```

### Start Server (if not running)
```bash
cd /home/ipfs/logel/dashboard
npm run server
```

### Stop Server
```bash
# Find the process ID
ps aux | grep "node server.cjs" | grep -v grep

# Kill it
kill <PID>
```

### Server Logs
The server runs in the foreground, so logs appear in the terminal where you started it.

## Troubleshooting

### 502 Bad Gateway
**Cause**: Server not running  
**Fix**: Start the server with `npm run server`

### Can't Login
**Cause**: Wrong credentials  
**Fix**: Check `.env` file for `DASHBOARD_USER` and `DASHBOARD_PASSWORD`

### No Data Showing
**Cause**: VM agent not running  
**Fix**: Start VM agent with `sudo ./vmagent` in `/home/ipfs/logel/`

## Production Setup

For production, use PM2 or systemd to keep the server running:

### Option 1: PM2 (Recommended)
```bash
# Install PM2
npm install -g pm2

# Start dashboard
cd /home/ipfs/logel/dashboard
pm2 start server.cjs --name logel-dashboard

# Save PM2 config
pm2 save

# Setup PM2 to start on boot
pm2 startup
```

### Option 2: Systemd Service
Create `/etc/systemd/system/logel-dashboard.service`:
```ini
[Unit]
Description=Logel VM Monitoring Dashboard
After=network.target

[Service]
Type=simple
User=ipfs
WorkingDirectory=/home/ipfs/logel/dashboard
ExecStart=/usr/bin/node server.cjs
Restart=always
RestartSec=10
Environment=NODE_ENV=production

[Install]
WantedBy=multi-user.target
```

Then:
```bash
sudo systemctl daemon-reload
sudo systemctl enable logel-dashboard
sudo systemctl start logel-dashboard
sudo systemctl status logel-dashboard
```

## URLs

- **Dashboard**: https://ipfs.safebox.cfd/logel/
- **API Health**: https://ipfs.safebox.cfd/logel/ping
- **Login**: https://ipfs.safebox.cfd/logel/api/login (POST)

## Security Notes

1. **Change default password** in `.env`
2. **Use strong JWT secret** (random 32+ characters)
3. **Keep .env file secure** (never commit to git)
4. **HTTPS only** (already configured via Nginx)

---

**Dashboard is ready to use!** 🎉
