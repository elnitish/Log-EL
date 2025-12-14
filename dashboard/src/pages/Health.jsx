import { useState, useEffect } from 'react';
import { CheckCircle, AlertCircle, Activity, Shield, Clock, Database, Hash } from 'lucide-react';
import dataPoller from '../services/dataPoller';
import { formatBytes, formatTimestamp } from '../utils/formatters';

function Health() {
    const [currentData, setCurrentData] = useState(null);
    const [lastUpdate, setLastUpdate] = useState(null);

    useEffect(() => {
        const unsubscribe = dataPoller.subscribe((sample) => {
            setCurrentData(sample.data);
            setLastUpdate(sample.timestamp);
        });

        return () => unsubscribe();
    }, []);

    if (!currentData) {
        return (
            <div className="flex items-center justify-center h-64">
                <div className="text-center">
                    <div className="w-12 h-12 border-4 border-purple-600 border-t-transparent rounded-full animate-spin mx-auto mb-4"></div>
                    <p className="text-dark-400">Loading health data...</p>
                </div>
            </div>
        );
    }

    const health = currentData.health;
    const isHealthy = health?.status === 'healthy';

    const metrics = [
        {
            icon: Activity,
            label: 'Version',
            value: health?.version || 'N/A',
            color: 'text-purple-500',
        },
        {
            icon: Database,
            label: 'Agent Memory (RSS)',
            value: formatBytes(health?.agent_rss_kb),
            color: 'text-primary-500',
        },
        {
            icon: Clock,
            label: 'Sample Interval',
            value: `${health?.sample_interval_sec || 0}s`,
            color: 'text-purple-500',
        },
        {
            icon: Shield,
            label: 'Permission Mode',
            value: health?.permission_mode || 'N/A',
            color: health?.permission_mode === 'privileged' ? 'text-primary-500' : 'text-dark-500',
        },
        {
            icon: Hash,
            label: 'System Samples',
            value: health?.system_sample_count?.toLocaleString() || '0',
            color: 'text-purple-500',
        },
    ];

    return (
        <div className="space-y-6">
            {/* Page Header */}
            <div>
                <h2 className="text-2xl font-bold gradient-text mb-2">Health Status</h2>
                <p className="text-dark-400">VM Agent health and diagnostics</p>
            </div>

            {/* Status Card */}
            <div className="card p-8">
                <div className="flex items-center gap-4 mb-6">
                    {isHealthy ? (
                        <div className="p-4 bg-green-950/50 rounded-full">
                            <CheckCircle className="w-12 h-12 text-green-500" />
                        </div>
                    ) : (
                        <div className="p-4 bg-primary-950/50 rounded-full">
                            <AlertCircle className="w-12 h-12 text-primary-500" />
                        </div>
                    )}
                    <div>
                        <h3 className="text-2xl font-bold text-dark-700">
                            {isHealthy ? 'System Healthy' : 'System Issues Detected'}
                        </h3>
                        <p className="text-dark-400 mt-1">
                            Agent is {isHealthy ? 'running normally' : 'experiencing problems'}
                        </p>
                    </div>
                </div>

                {/* Status Indicator */}
                <div className="flex items-center gap-2">
                    <div className={`w-3 h-3 rounded-full ${isHealthy ? 'bg-green-500 animate-pulse' : 'bg-primary-500'}`}></div>
                    <span className="text-sm text-dark-400">
                        Status: <span className={isHealthy ? 'text-green-500' : 'text-primary-500'}>{health?.status}</span>
                    </span>
                </div>
            </div>

            {/* Metrics Grid */}
            <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
                {metrics.map((metric, index) => {
                    const Icon = metric.icon;
                    return (
                        <div key={index} className="stat-card">
                            <div className="flex items-start gap-3">
                                <div className={`p-2 rounded-lg bg-dark-200 ${metric.color}`}>
                                    <Icon className="w-5 h-5" />
                                </div>
                                <div className="flex-1 min-w-0">
                                    <div className="text-xs text-dark-400 uppercase tracking-wide mb-1">
                                        {metric.label}
                                    </div>
                                    <div className="text-lg font-bold text-dark-700 truncate">
                                        {metric.value}
                                    </div>
                                </div>
                            </div>
                        </div>
                    );
                })}
            </div>

            {/* Last Update */}
            <div className="card p-6">
                <div className="flex items-center justify-between">
                    <div>
                        <h4 className="text-sm font-semibold text-dark-600 mb-1">Last Updated</h4>
                        <p className="text-lg font-mono text-purple-500">{formatTimestamp(lastUpdate)}</p>
                    </div>
                    <div className="flex items-center gap-2 text-sm text-dark-400">
                        <div className="w-2 h-2 bg-green-500 rounded-full animate-pulse"></div>
                        <span>Auto-refresh: 5s</span>
                    </div>
                </div>
            </div>
        </div>
    );
}

export default Health;
