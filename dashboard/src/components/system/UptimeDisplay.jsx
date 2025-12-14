import { useState, useEffect } from 'react';
import { Clock } from 'lucide-react';
import { formatUptime } from '../../utils/formatters';

function UptimeDisplay({ data }) {
    const [displayUptime, setDisplayUptime] = useState(0);
    const baseUptime = data?.system?.uptime_sec || 0;

    useEffect(() => {
        setDisplayUptime(baseUptime);

        // Auto-increment every second
        const interval = setInterval(() => {
            setDisplayUptime(prev => prev + 1);
        }, 1000);

        return () => clearInterval(interval);
    }, [baseUptime]);

    return (
        <div className="card p-6">
            <div className="flex items-center gap-3">
                <div className="p-3 bg-dark-200 rounded-lg">
                    <Clock className="w-6 h-6 text-purple-500" />
                </div>
                <div>
                    <div className="text-xs text-dark-400 uppercase tracking-wide mb-1">
                        System Uptime
                    </div>
                    <div className="text-2xl font-bold gradient-text">
                        {formatUptime(displayUptime)}
                    </div>
                </div>
            </div>
        </div>
    );
}

export default UptimeDisplay;
