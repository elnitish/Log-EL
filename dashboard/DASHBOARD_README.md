# Logel VM Monitoring Dashboard

A professional real-time VM monitoring dashboard with live charts and graphs that refresh every 5 seconds. Built with React, TailwindCSS, and Recharts with a stunning **red, black, and purple** theme.

![Dashboard Theme](https://img.shields.io/badge/Theme-Red%20%7C%20Black%20%7C%20Purple-purple?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Production%20Ready-success?style=for-the-badge)

## ✨ Features

### 🎨 Beautiful Dark Theme
- **Red, Black, Purple** color scheme inspired by Grafana and Datadog
- Smooth gradients and animations
- Developer-focused monospaced fonts (JetBrains Mono)
- Glassmorphism effects and subtle shadows

### 📊 Live Data Visualization
- **5-second auto-refresh** - All metrics update in real-time
- **60-sample history buffer** - 5 minutes of rolling data
- **Smooth chart animations** - No flickering or layout shifts
- **Responsive design** - Works on desktop, tablet, and mobile

### 📈 5 Specialized Pages

#### 1. **Overview** - Quick System Summary
- Animated CPU usage gauge (semi-circular)
- Animated memory usage gauge
- Load average bar chart (1m, 5m, 15m)
- Quick stats cards: hostname, kernel, OS, processes, uptime, permission mode

#### 2. **System Metrics** - Live Performance Charts
- CPU line chart (user/system/idle/steal) - 60 samples
- Memory stacked area chart (used/cached/buffers)
- Swap memory cards with progress bar
- Load average sparkline
- Auto-incrementing uptime display

#### 3. **CPU Cores** - Per-Core Monitoring
- Grid of cards, one per CPU core
- Individual sparkline graphs for each core
- User/System/Idle breakdown
- Color-coded usage indicators
- "No data" state for idle cores

#### 4. **Processes** - Real-Time Process Table
- Sortable by CPU, Memory, PID, Name
- Search/filter by name, PID, or command
- Color-coded CPU and memory usage
- Smooth row updates without flickering
- Tooltips for long command lines
- Shows: PID, Name, Command, CPU%, Memory, VSize, Threads, UID/GID, State

#### 5. **Health** - Agent Status
- Health status indicator (green = healthy)
- Agent version and memory usage
- Sample interval and permission mode
- System sample count
- Last updated timestamp

## 🚀 Quick Start

### Prerequisites
- Node.js 18+ and npm
- VM Agent running on port 9357
- Dashboard API credentials

### Installation

```bash
cd /home/ipfs/logel/dashboard

# Install dependencies
npm install

# Development mode (with hot reload)
npm run dev

# Build for production
npm run build

# Preview production build
npm run preview
```

### Running the Backend API

The dashboard requires the Node.js backend API to proxy requests to the VM agent:

```bash
# Start the API server (serves dashboard + API)
npm run server

# Or with auto-reload during development
npm run server:dev
```

The server will start on `http://127.0.0.1:2345`

### Environment Configuration

Create a `.env` file (copy from `.env.example`):

```bash
# VM Agent Configuration
VMAGENT_URL=http://127.0.0.1:9357
VMAGENT_TOKEN=your-secret-token-here

# Dashboard Authentication
DASHBOARD_USER=admin
DASHBOARD_PASSWORD=your-secure-password

# JWT Configuration
JWT_SECRET=your-jwt-secret-key-here
JWT_EXPIRES_IN=24h

# Server Configuration
PORT=2345
NODE_ENV=production
```

## 📁 Project Structure

```
dashboard/
├── src/
│   ├── components/
│   │   ├── Login.jsx              # Authentication page
│   │   ├── Layout.jsx             # Main layout with sidebar
│   │   ├── Sidebar.jsx            # Navigation sidebar
│   │   ├── overview/              # Overview page components
│   │   │   ├── CPUGauge.jsx
│   │   │   ├── MemoryGauge.jsx
│   │   │   ├── LoadAverageChart.jsx
│   │   │   └── QuickStats.jsx
│   │   ├── system/                # System metrics components
│   │   │   ├── CPUChart.jsx
│   │   │   ├── MemoryChart.jsx
│   │   │   ├── SwapCards.jsx
│   │   │   ├── LoadSparkline.jsx
│   │   │   └── UptimeDisplay.jsx
│   │   ├── cores/                 # CPU cores components
│   │   │   └── CoreCard.jsx
│   │   └── processes/             # Process table component
│   │       └── ProcessTable.jsx
│   ├── pages/
│   │   ├── Overview.jsx           # Page 1: Overview
│   │   ├── SystemMetrics.jsx      # Page 2: System Metrics
│   │   ├── CPUCores.jsx           # Page 3: CPU Cores
│   │   ├── Processes.jsx          # Page 4: Processes
│   │   └── Health.jsx             # Page 5: Health Status
│   ├── services/
│   │   ├── api.js                 # API client with JWT auth
│   │   └── dataPoller.js          # 5-second polling service
│   ├── utils/
│   │   ├── formatters.js          # Formatting utilities
│   │   └── mockData.js            # Mock data generator
│   ├── App.jsx                    # Main app component
│   ├── main.jsx                   # React entry point
│   └── index.css                  # Global styles + Tailwind
├── public/
│   ├── index.html                 # Production HTML
│   └── assets/                    # Built JS/CSS bundles
├── server.js                      # Express API server
├── vite.config.js                 # Vite build config
├── tailwind.config.js             # TailwindCSS config
├── postcss.config.js              # PostCSS config
└── package.json                   # Dependencies

```

## 🎨 Color Palette

The dashboard uses a carefully crafted red, black, and purple color scheme:

- **Primary Red**: `#ef4444` (red-500) to `#7f1d1d` (red-900)
- **Purple**: `#a855f7` (purple-500) to `#581c87` (purple-900)
- **Dark Backgrounds**: `#18181b` to `#3f3f46` (zinc shades)
- **Gradients**: Red-to-purple gradients for buttons and highlights

## 🔧 API Endpoints

The backend API provides these endpoints:

- `POST /api/login` - Authenticate and get JWT token
- `GET /api/health` - VM agent health status
- `GET /api/system` - System metrics
- `GET /api/processes` - Process list (sortable, filterable)
- `GET /api/processes/:pid` - Single process details
- `GET /api/all` - Combined endpoint (health + system + processes)
- `GET /ping` - API health check

All endpoints (except `/api/login` and `/ping`) require JWT authentication via `Authorization: Bearer <token>` header.

## 🧪 Testing

### With Mock Data

The dashboard includes a mock data generator for testing without a real VM agent:

1. Edit `src/services/dataPoller.js`
2. Import mock data: `import { generateMockData } from '../utils/mockData'`
3. Replace API call with mock data in the `poll()` method

### With Real VM Agent

1. Ensure VM agent is running: `sudo ./vmagent`
2. Start the dashboard API: `npm run server`
3. Open browser to `http://localhost:2345`
4. Login with credentials from `.env`
5. Verify all 5 pages display live data

## 🚀 Production Deployment

### Build

```bash
npm run build
```

This creates optimized production files in `public/`:
- `index.html` - Main HTML file
- `assets/index-*.css` - Minified CSS (~20 KB)
- `assets/index-*.js` - Minified JS bundle (~610 KB, ~168 KB gzipped)

### Serve

The Express server (`server.js`) serves both the static dashboard and the API:

```bash
npm run server
```

Or use a process manager like PM2:

```bash
pm2 start server.js --name logel-dashboard
```

### Nginx Configuration

For production, use Nginx as a reverse proxy (see `nginx-ipfs-receiver.conf` for reference).

## 📊 Performance

- **Initial Load**: ~170 KB gzipped (JS + CSS)
- **API Polling**: Every 5 seconds (~5-10 KB per request)
- **Memory Usage**: ~50-100 MB in browser
- **Chart Rendering**: 60 FPS with smooth animations

## 🎯 Browser Support

- Chrome/Edge 90+
- Firefox 88+
- Safari 14+
- Mobile browsers (iOS Safari, Chrome Mobile)

## 🔐 Security

- JWT-based authentication with configurable expiration
- Token stored in localStorage
- Auto-logout on 401/403 responses
- API runs on loopback (127.0.0.1) by default
- VM agent token authentication

## 📝 License

MIT

## 🙏 Credits

Built with:
- [React 18](https://react.dev/)
- [Vite 5](https://vitejs.dev/)
- [TailwindCSS 3](https://tailwindcss.com/)
- [Recharts 2](https://recharts.org/)
- [Lucide Icons](https://lucide.dev/)
- [JetBrains Mono Font](https://www.jetbrains.com/lp/mono/)

---

**Logel VM Agent Dashboard** - Real-time monitoring made beautiful 🚀
