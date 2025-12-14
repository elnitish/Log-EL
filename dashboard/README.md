# Logel Dashboard API

Node.js proxy API for VM Agent with JWT authentication.

## Quick Start

### 1. Install Dependencies
```bash
cd /home/ipfs/logel/dashboard
npm install
```

### 2. Configure Environment
```bash
cp .env.example .env
nano .env
```

Set these values:
- `VMAGENT_TOKEN` - Copy from `/etc/vmagent/token`
- `DASHBOARD_USER` - Your username
- `DASHBOARD_PASSWORD` - Your password
- `JWT_SECRET` - Generate with: `openssl rand -hex 32`

### 3. Run in Development
```bash
npm start
```

### 4. Install as Service
```bash
sudo cp logel-dashboard.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable logel-dashboard
sudo systemctl start logel-dashboard
sudo systemctl status logel-dashboard
```

## API Endpoints

### Authentication

**POST /api/login**
```bash
curl -X POST http://localhost:2345/api/login \
  -H "Content-Type: application/json" \
  -d '{"username":"admin","password":"changeme"}'
```

Response:
```json
{
  "success": true,
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "expiresIn": "24h",
  "user": {"username": "admin"}
}
```

### VM Metrics (requires JWT)

**GET /api/health**
```bash
TOKEN="your-jwt-token"
curl -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/health
```

**GET /api/system**
```bash
curl -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/system
```

**GET /api/processes?sort=cpu&limit=10**
```bash
curl -H "Authorization: Bearer $TOKEN" \
  "http://localhost:2345/api/processes?sort=cpu&limit=10"
```

**GET /api/all** (combined endpoint)
```bash
curl -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/all
```

## Nginx Configuration

Add to your domain's nginx config:

```nginx
location /logel/ {
    proxy_pass http://127.0.0.1:3000/;
    proxy_http_version 1.1;
    proxy_set_header Upgrade $http_upgrade;
    proxy_set_header Connection 'upgrade';
    proxy_set_header Host $host;
    proxy_cache_bypass $http_upgrade;
    proxy_set_header X-Real-IP $remote_addr;
    proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
}
```

Then reload nginx:
```bash
sudo nginx -t
sudo systemctl reload nginx
```

## Testing

```bash
# 1. Login and get token
TOKEN=$(curl -s -X POST http://localhost:2345/api/login \
  -H "Content-Type: application/json" \
  -d '{"username":"admin","password":"changeme"}' | jq -r '.token')

# 2. Test endpoints
curl -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/health | jq .
curl -H "Authorization: Bearer $TOKEN" http://localhost:2345/api/processes | jq .
```

## Security Notes

- API binds to `127.0.0.1` only (not exposed externally)
- Use Nginx reverse proxy for external access
- JWT tokens expire after 24h (configurable)
- Change default credentials in `.env`
- Use strong JWT_SECRET (32+ random characters)
