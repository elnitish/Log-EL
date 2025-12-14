import { useState, useEffect } from 'react';
import dataPoller from '../services/dataPoller';
import CoreCard from '../components/cores/CoreCard';

function CPUCores() {
    const [currentData, setCurrentData] = useState(null);
    const [history, setHistory] = useState([]);

    useEffect(() => {
        const unsubscribe = dataPoller.subscribe((sample) => {
            setCurrentData(sample.data);
        });

        // Get initial history
        setHistory(dataPoller.getHistory());

        // Update history every 5 seconds
        const interval = setInterval(() => {
            setHistory(dataPoller.getHistory());
        }, 5000);

        return () => {
            unsubscribe();
            clearInterval(interval);
        };
    }, []);

    if (!currentData || history.length === 0) {
        return (
            <div className="flex items-center justify-center h-64">
                <div className="text-center">
                    <div className="w-12 h-12 border-4 border-purple-600 border-t-transparent rounded-full animate-spin mx-auto mb-4"></div>
                    <p className="text-dark-400">Loading CPU cores...</p>
                </div>
            </div>
        );
    }

    const cpuCores = currentData?.system?.data?.cpu_cores || [];

    return (
        <div className="space-y-6">
            {/* Page Header */}
            <div>
                <h2 className="text-2xl font-bold gradient-text mb-2">CPU Cores</h2>
                <p className="text-dark-400">Per-core performance monitoring</p>
            </div>

            {/* Cores Grid */}
            {cpuCores.length > 0 ? (
                <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 xl:grid-cols-4 gap-4">
                    {cpuCores.map((core) => (
                        <CoreCard key={core.core_id} coreData={core} history={history} />
                    ))}
                </div>
            ) : (
                <div className="card p-12 text-center">
                    <p className="text-dark-400">No CPU core data available</p>
                </div>
            )}
        </div>
    );
}

export default CPUCores;
