import { useState, useEffect } from 'react';
import dataPoller from '../services/dataPoller';
import CPUGauge from '../components/overview/CPUGauge';
import MemoryGauge from '../components/overview/MemoryGauge';
import LoadAverageChart from '../components/overview/LoadAverageChart';
import QuickStats from '../components/overview/QuickStats';

function Overview() {
    const [currentData, setCurrentData] = useState(null);

    useEffect(() => {
        const unsubscribe = dataPoller.subscribe((sample) => {
            setCurrentData(sample.data);
        });

        return () => unsubscribe();
    }, []);

    if (!currentData) {
        return (
            <div className="flex items-center justify-center h-64">
                <div className="text-center">
                    <div className="w-12 h-12 border-4 border-purple-600 border-t-transparent rounded-full animate-spin mx-auto mb-4"></div>
                    <p className="text-dark-400">Loading data...</p>
                </div>
            </div>
        );
    }

    return (
        <div className="space-y-6">
            {/* Page Header */}
            <div>
                <h2 className="text-2xl font-bold gradient-text mb-2">Overview</h2>
                <p className="text-dark-400">Real-time VM monitoring dashboard</p>
            </div>

            {/* Gauges */}
            <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
                <CPUGauge data={currentData} />
                <MemoryGauge data={currentData} />
                <LoadAverageChart data={currentData} />
            </div>

            {/* Quick Stats */}
            <div>
                <h3 className="text-lg font-semibold text-dark-600 mb-4">System Information</h3>
                <QuickStats data={currentData} />
            </div>
        </div>
    );
}

export default Overview;
