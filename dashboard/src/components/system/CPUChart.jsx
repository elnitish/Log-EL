import { LineChart, Line, XAxis, YAxis, CartesianGrid, Tooltip, Legend, ResponsiveContainer } from 'recharts';
import { formatTimestamp } from '../../utils/formatters';

function CPUChart({ history }) {
    const chartData = history.map((sample, index) => ({
        index,
        time: new Date(sample.timestamp).toLocaleTimeString(),
        user: sample.data.system?.data?.cpu_total?.user_pct || 0,
        system: sample.data.system?.data?.cpu_total?.system_pct || 0,
        idle: sample.data.system?.data?.cpu_total?.idle_pct || 0,
        steal: sample.data.system?.data?.cpu_total?.steal_pct || 0,
    }));

    const CustomTooltip = ({ active, payload, label }) => {
        if (active && payload && payload.length) {
            return (
                <div className="bg-dark-100 border border-dark-200 rounded-lg p-3 shadow-lg">
                    <p className="text-sm text-dark-400 mb-2">{payload[0]?.payload.time}</p>
                    {payload.map((entry, index) => (
                        <div key={index} className="flex items-center justify-between gap-4 text-sm">
                            <span style={{ color: entry.color }}>{entry.name}:</span>
                            <span className="font-bold" style={{ color: entry.color }}>
                                {entry.value.toFixed(1)}%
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
            <h3 className="text-lg font-semibold text-dark-600 mb-4">CPU Usage Over Time</h3>

            <ResponsiveContainer width="100%" height={300}>
                <LineChart data={chartData} margin={{ top: 5, right: 20, left: 0, bottom: 5 }}>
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
                        domain={[0, 100]}
                        label={{ value: '%', angle: -90, position: 'insideLeft', style: { fill: '#71717a' } }}
                    />
                    <Tooltip content={<CustomTooltip />} />
                    <Legend
                        wrapperStyle={{ fontSize: '12px' }}
                        iconType="line"
                    />
                    <Line
                        type="monotone"
                        dataKey="user"
                        stroke="#a855f7"
                        strokeWidth={2}
                        dot={false}
                        name="User"
                        isAnimationActive={true}
                    />
                    <Line
                        type="monotone"
                        dataKey="system"
                        stroke="#ef4444"
                        strokeWidth={2}
                        dot={false}
                        name="System"
                        isAnimationActive={true}
                    />
                    <Line
                        type="monotone"
                        dataKey="idle"
                        stroke="#71717a"
                        strokeWidth={2}
                        dot={false}
                        name="Idle"
                        isAnimationActive={true}
                    />
                    <Line
                        type="monotone"
                        dataKey="steal"
                        stroke="#f59e0b"
                        strokeWidth={1}
                        dot={false}
                        name="Steal"
                        isAnimationActive={true}
                        strokeDasharray="5 5"
                    />
                </LineChart>
            </ResponsiveContainer>
        </div>
    );
}

export default CPUChart;
