// API Configuration
// Use /api for local development (port 2345), /logel/api for production
const isLocal = window.location.port === '2345' || window.location.hostname === 'localhost' || window.location.hostname === '127.0.0.1';
const API_BASE = isLocal
    ? `${window.location.origin}/api`
    : `${window.location.origin}/logel/api`;

console.log('API Base URL:', API_BASE);

// API Client
class APIClient {
    constructor() {
        this.token = localStorage.getItem('token');
    }

    setToken(token) {
        this.token = token;
        localStorage.setItem('token', token);
    }

    clearToken() {
        this.token = null;
        localStorage.removeItem('token');
    }

    async request(endpoint, options = {}) {
        const headers = {
            'Content-Type': 'application/json',
            ...options.headers,
        };

        if (this.token) {
            headers['Authorization'] = `Bearer ${this.token}`;
        }

        try {
            const response = await fetch(`${API_BASE}${endpoint}`, {
                ...options,
                headers,
            });

            const data = await response.json();

            // Handle authentication errors
            if (response.status === 401 || response.status === 403) {
                this.clearToken();
                window.location.reload();
                throw new Error('Authentication failed');
            }

            if (!response.ok) {
                throw new Error(data.error || 'Request failed');
            }

            return data;
        } catch (error) {
            console.error('API request failed:', error);
            throw error;
        }
    }

    // Authentication
    async login(username, password) {
        const data = await this.request('/login', {
            method: 'POST',
            body: JSON.stringify({ username, password }),
        });

        if (data.success && data.token) {
            this.setToken(data.token);
        }

        return data;
    }

    // Data endpoints
    async fetchAllData() {
        return this.request('/all');
    }

    async fetchHealth() {
        return this.request('/health');
    }

    async fetchSystem() {
        return this.request('/system');
    }

    async fetchProcesses(sort = 'cpu', limit = 20) {
        return this.request(`/processes?sort=${sort}&limit=${limit}`);
    }

    async fetchProcess(pid) {
        return this.request(`/processes/${pid}`);
    }
}

export const api = new APIClient();
export default api;
