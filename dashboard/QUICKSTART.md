# 🚀 Quick Start Guide

## Dashboard is Ready!

Your VM monitoring dashboard is **built and running** on:
**http://127.0.0.1:2345**

## Current Status

✅ **Server Running**: Dashboard API is live on port 2345  
✅ **Build Complete**: Production bundle ready (168 KB gzipped)  
✅ **All Pages Ready**: 5 pages with red/black/purple theme  
✅ **Auto-Refresh**: Updates every 5 seconds  

## Access the Dashboard

1. **Open your browser**: http://127.0.0.1:2345
2. **Login** with credentials from `.env`:
   - Username: `admin` (default)
   - Password: Check your `.env` file
3. **Navigate** through 5 pages:
   - Overview - Gauges and quick stats
   - System Metrics - Live charts
   - CPU Cores - Per-core monitoring
   - Processes - Sortable table
   - Health - Agent status

## Quick Commands

```bash
# Start dashboard (if not running)
npm run server

# Or use the quick start script
./start-dashboard.sh

# Development mode (with hot reload)
npm run dev

# Rebuild dashboard
npm run build
```

## Troubleshooting

### VM Agent Not Running?
The dashboard needs the VM agent running on port 9357:
```bash
cd /home/ipfs/logel
sudo ./vmagent
```

### Can't Login?
Check your `.env` file for correct credentials:
```bash
cat .env | grep DASHBOARD
```

### Port Already in Use?
Change the port in `.env`:
```env
PORT=3000  # or any other port
```

## What's Next?

1. **Test with real data**: Ensure VM agent is running
2. **Customize theme**: Edit `tailwind.config.js` for color changes
3. **Add features**: Extend components in `src/components/`
4. **Deploy**: Use Nginx reverse proxy (see `nginx-ipfs-receiver.conf`)

## File Locations

- **Dashboard**: `/home/ipfs/logel/dashboard/`
- **Production Build**: `/home/ipfs/logel/dashboard/public/`
- **Server**: `/home/ipfs/logel/dashboard/server.cjs`
- **Config**: `/home/ipfs/logel/dashboard/.env`

## Documentation

- 📖 Full README: `DASHBOARD_README.md`
- 📝 Walkthrough: See artifacts in conversation
- 🔧 Implementation Plan: See artifacts in conversation

---

**Enjoy your beautiful VM monitoring dashboard!** 🎉
