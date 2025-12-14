import { useState, useEffect } from 'react';
import dataPoller from '../services/dataPoller';
import CPUChart from '../components/system/CPUChart';
import MemoryChart from '../components/system/MemoryChart';
import SwapCards from '../components/system/SwapCards';
import LoadSparkline from '../components/system/LoadSparkline';
import UptimeDisplay from '../components/system/UptimeDisplay';

function SystemMetrics() {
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
          <p className="text-dark-400">Loading metrics...</p>
        </div>
      </div>
    );
  }

  return (
    <div className="space-y-6">
      {/* Page Header */}
      <div>
        <h2 className="text-2xl font-bold gradient-text mb-2">System Metrics</h2>
        <p className="text-dark-400">Live performance charts and graphs</p>
      </div>

      {/* Charts */}
      <div className="space-y-6">
        <CPUChart history={history} />
        <MemoryChart history={history} />
      </div>

      {/* Bottom Row */}
      <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
        <SwapCards data={currentData} />
        <LoadSparkline history={history} />
        <UptimeDisplay data={currentData} />
      </div>
    </div>
  );
}

export default SystemMetrics;
