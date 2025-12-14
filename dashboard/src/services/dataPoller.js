import api from './api';

class DataPoller {
    constructor() {
        this.interval = null;
        this.pollIntervalMs = 5000; // 5 seconds
        this.maxHistorySize = 60; // 60 samples = 5 minutes at 5-second intervals
        this.history = [];
        this.listeners = new Set();
        this.isRunning = false;
        this.currentData = null;
    }

    // Start polling
    start() {
        if (this.isRunning) return;

        this.isRunning = true;
        this.poll(); // Initial poll
        this.interval = setInterval(() => this.poll(), this.pollIntervalMs);
        console.log('Data poller started');
    }

    // Stop polling
    stop() {
        if (this.interval) {
            clearInterval(this.interval);
            this.interval = null;
        }
        this.isRunning = false;
        console.log('Data poller stopped');
    }

    // Poll the API
    async poll() {
        try {
            const response = await api.fetchAllData();

            if (response.success && response.data) {
                const sample = {
                    timestamp: new Date().toISOString(),
                    data: response.data,
                };

                // Log the data in JSON format
                console.log('=== Data Update ===');
                console.log('Timestamp:', sample.timestamp);
                console.log('Data (JSON):', JSON.stringify(response.data, null, 2));
                console.log('==================');

                this.currentData = sample;
                this.addToHistory(sample);
                this.notifyListeners(sample);
            }
        } catch (error) {
            console.error('Polling error:', error);
            // Continue polling even on error
        }
    }

    // Add sample to history
    addToHistory(sample) {
        this.history.push(sample);

        // Keep only last N samples
        if (this.history.length > this.maxHistorySize) {
            this.history.shift();
        }
    }

    // Get current data
    getCurrentData() {
        return this.currentData;
    }

    // Get history
    getHistory() {
        return this.history;
    }

    // Subscribe to updates
    subscribe(callback) {
        this.listeners.add(callback);

        // Immediately call with current data if available
        if (this.currentData) {
            callback(this.currentData);
        }

        // Return unsubscribe function
        return () => {
            this.listeners.delete(callback);
        };
    }

    // Notify all listeners
    notifyListeners(data) {
        this.listeners.forEach(callback => {
            try {
                callback(data);
            } catch (error) {
                console.error('Listener error:', error);
            }
        });
    }

    // Clear history
    clearHistory() {
        this.history = [];
    }

    // Set poll interval
    setPollInterval(ms) {
        this.pollIntervalMs = ms;
        if (this.isRunning) {
            this.stop();
            this.start();
        }
    }
}

// Create singleton instance
export const dataPoller = new DataPoller();
export default dataPoller;
