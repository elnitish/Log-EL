import { AreaChart, Area, XAxis, YAxis, CartesianGrid, Tooltip, ResponsiveContainer } from 'recharts';
import { formatBytes } from '../../utils/formatters';

function MemoryChart({ history }) {
    const chartData = history.map((sample, index) => {
        const mem = sample.data.system?.data?.memory;
        return {
            index,
            time: new Date(sample.timestamp).toLocaleTimeString(),
            used: (mem?.used_kb || 0) / 1024, // Convert to MB
            buffers: (mem?.buffers_kb || 0) / 1024,
            cached: (mem?.cached_kb || 0) / 1024,
            available: (mem?.available_kb || 0) / 1024,
        };
    });

    const CustomTooltip = ({ active, payload }) => {
        if (active && payload && payload.length) {
            return (
                <div className="bg-dark-100 border border-dark-200 rounded-lg p-3 shadow-lg">
                    <p className="text-sm text-dark-400 mb-2">{payload[0]?.payload.time}</p>
                    {payload.map((entry, index) => (
                        <div key={index} className="flex items-center justify-between gap-4 text-sm">
                            <span style={{ color: entry.color }}>{entry.name}:</span>
                            <span className="font-bold" style={{ color: entry.color }}>
                                {(entry.value).toFixed(0)} MB
                            </span>
                        </div>
                    ))}
                </div>
            );
        }
        return null;
    };

    return (
        <div className="card p-6">
            <h3 className="text-lg font-semibold text-dark-600 mb-4">Memory Usage Over Time</h3>

            <ResponsiveContainer width="100%" height={300}>
                <AreaChart data={chartData} margin={{ top: 5, right: 20, left: 0, bottom: 5 }}>
                    <defs>
                        <linearGradient id="colorUsed" x1="0" y1="0" x2="0" y2="1">
                            <stop offset="5%" stopColor="#ef4444" stopOpacity={0.8} />
                            <stop offset="95%" stopColor="#ef4444" stopOpacity={0.1} />
                        </linearGradient>
                        <linearGradient id="colorCached" x1="0" y1="0" x2="0" y2="1">
                            <stop offset="5%" stopColor="#a855f7" stopOpacity={0.8} />
                            <stop offset="95%" stopColor="#a855f7" stopOpacity={0.1} />
                        </linearGradient>
                        <linearGradient id="colorBuffers" x1="0" y1="0" x2="0" y2="1">
                            <stop offset="5%" stopColor="#f59e0b" stopOpacity={0.8} />
                            <stop offset="95%" stopColor="#f59e0b" stopOpacity={0.1} />
                        </linearGradient>
                    </defs>
                    <CartesianGrid strokeDasharray="3 3" stroke="#3f3f46" />
                    <XAxis
                        dataKey="index"
                        stroke="#71717a"
                        style={{ fontSize: '12px' }}
                        tickFormatter={(value) => chartData[value]?.time.split(':').slice(1).join(':') || ''}
                    />
                    <YAxis
                        stroke="#71717a"
                        style={{ fontSize: '12px' }}
                        label={{ value: 'MB', angle: -90, position: 'insideLeft', style: { fill: '#71717a' } }}
                    />
                    <Tooltip content={<CustomTooltip />} />
                    <Area
                        type="monotone"
                        dataKey="used"
                        stackId="1"
                        stroke="#ef4444"
                        fill="url(#colorUsed)"
                        name="Used"
                    />
                    <Area
                        type="monotone"
                        dataKey="cached"
                        stackId="1"
                        stroke="#a855f7"
                        fill="url(#colorCached)"
                        name="Cached"
                    />
                    <Area
                        type="monotone"
                        dataKey="buffers"
                        stackId="1"
                        stroke="#f59e0b"
                        fill="url(#colorBuffers)"
                        name="Buffers"
                    />
                </AreaChart>
            </ResponsiveContainer>
        </div>
    );
}

export default MemoryChart;
