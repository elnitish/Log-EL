const express = require('express');
const jwt = require('jsonwebtoken');
const axios = require('axios');
const cors = require('cors');
require('dotenv').config();

const app = express();
const PORT = process.env.PORT || 2345;

// Middleware
app.use(express.json());
app.use(cors());

// Serve static files (dashboard)
app.use(express.static('public'));

// Configuration
const config = {
    vmagentUrl: process.env.VMAGENT_URL || 'http://127.0.0.1:9357',
    vmagentToken: process.env.VMAGENT_TOKEN,
    dashboardUser: process.env.DASHBOARD_USER || 'admin',
    dashboardPassword: process.env.DASHBOARD_PASSWORD,
    jwtSecret: process.env.JWT_SECRET,
    jwtExpiresIn: process.env.JWT_EXPIRES_IN || '24h'
};

// Validate configuration
if (!config.vmagentToken) {
    console.error('ERROR: VMAGENT_TOKEN not set in .env');
    process.exit(1);
}
if (!config.jwtSecret) {
    console.error('ERROR: JWT_SECRET not set in .env');
    process.exit(1);
}

// JWT Middleware
const authenticateJWT = (req, res, next) => {
    const authHeader = req.headers.authorization;

    if (!authHeader || !authHeader.startsWith('Bearer ')) {
        return res.status(401).json({
            success: false,
            error: 'Missing or invalid authorization header'
        });
    }

    const token = authHeader.substring(7);

    jwt.verify(token, config.jwtSecret, (err, user) => {
        if (err) {
            return res.status(403).json({
                success: false,
                error: 'Invalid or expired token'
            });
        }
        req.user = user;
        next();
    });
};

// Helper: Call VM Agent
async function callVMAgent(endpoint) {
    try {
        const response = await axios.get(`${config.vmagentUrl}${endpoint}`, {
            headers: {
                'X-Auth-Token': config.vmagentToken
            },
            timeout: 5000
        });
        return { success: true, data: response.data };
    } catch (error) {
        console.error(`Error calling VM agent ${endpoint}:`, error.message);
        return {
            success: false,
            error: error.response?.data || error.message
        };
    }
}

// Routes

// POST /api/login - Authenticate and get JWT
app.post('/api/login', (req, res) => {
    const { username, password } = req.body;

    if (!username || !password) {
        return res.status(400).json({
            success: false,
            error: 'Username and password required'
        });
    }

    if (username === config.dashboardUser && password === config.dashboardPassword) {
        const token = jwt.sign(
            { username, loginTime: new Date().toISOString() },
            config.jwtSecret,
            { expiresIn: config.jwtExpiresIn }
        );

        return res.json({
            success: true,
            token,
            expiresIn: config.jwtExpiresIn,
            user: { username }
        });
    }

    return res.status(401).json({
        success: false,
        error: 'Invalid credentials'
    });
});

// GET /api/health - VM Agent health
app.get('/api/health', authenticateJWT, async (req, res) => {
    const result = await callVMAgent('/health');
    res.json(result);
});

// GET /api/system - VM system metrics
app.get('/api/system', authenticateJWT, async (req, res) => {
    const result = await callVMAgent('/system');
    res.json(result);
});

// GET /api/processes - VM processes
app.get('/api/processes', authenticateJWT, async (req, res) => {
    const { sort = 'cpu', limit = 20 } = req.query;
    const result = await callVMAgent(`/processes?sort=${sort}&limit=${limit}`);
    res.json(result);
});

// GET /api/processes/:pid - Single process
app.get('/api/processes/:pid', authenticateJWT, async (req, res) => {
    const { pid } = req.params;
    const result = await callVMAgent(`/processes/${pid}`);
    res.json(result);
});

// GET /api/all - Combined endpoint (health + system + processes)
app.get('/api/all', authenticateJWT, async (req, res) => {
    const [health, system, processes] = await Promise.all([
        callVMAgent('/health'),
        callVMAgent('/system'),
        callVMAgent('/processes?sort=cpu&limit=10')
    ]);

    res.json({
        success: health.success && system.success && processes.success,
        data: {
            health: health.data,
            system: system.data,
            processes: processes.data
        },
        timestamp: new Date().toISOString()
    });
});

// Health check for the API itself
app.get('/ping', (req, res) => {
    res.json({
        success: true,
        service: 'logel-dashboard',
        version: '1.0.0',
        uptime: process.uptime(),
        timestamp: new Date().toISOString()
    });
});

// Error handling
app.use((err, req, res, next) => {
    console.error('Error:', err);
    res.status(500).json({
        success: false,
        error: 'Internal server error'
    });
});

// 404 handler
app.use((req, res) => {
    res.status(404).json({
        success: false,
        error: 'Endpoint not found'
    });
});

// Start server
app.listen(PORT, '127.0.0.1', () => {
    console.log(`✓ Logel Dashboard API running on http://127.0.0.1:${PORT}`);
    console.log(`✓ VM Agent URL: ${config.vmagentUrl}`);
    console.log(`✓ JWT expires in: ${config.jwtExpiresIn}`);
    console.log(`✓ Environment: ${process.env.NODE_ENV || 'development'}`);
});
