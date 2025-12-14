import { BarChart, Bar, XAxis, YAxis, CartesianGrid, Tooltip, ResponsiveContainer } from 'recharts';

function LoadAverageChart({ data }) {
    const loadData = data?.system?.data?.loadavg;

    const chartData = [
        { name: '1m', value: loadData?.['1min'] || 0 },
        { name: '5m', value: loadData?.['5min'] || 0 },
        { name: '15m', value: loadData?.['15min'] || 0 },
    ];

    const CustomTooltip = ({ active, payload }) => {
        if (active && payload && payload.length) {
            return (
                <div className="bg-dark-100 border border-dark-200 rounded-lg p-3 shadow-lg">
                    <p className="text-sm text-dark-600 font-semibold">{payload[0].payload.name} Load</p>
                    <p className="text-lg text-purple-500 font-bold">{payload[0].value.toFixed(2)}</p>
                </div>
            );
        }
        return null;
    };

    return (
        <div className="stat-card">
            <h3 className="text-lg font-semibold text-dark-600 mb-4">Load Average</h3>

            <ResponsiveContainer width="100%" height={200}>
                <BarChart data={chartData} margin={{ top: 10, right: 10, left: -20, bottom: 0 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="#3f3f46" />
                    <XAxis
                        dataKey="name"
                        stroke="#71717a"
                        style={{ fontSize: '12px' }}
                    />
                    <YAxis
                        stroke="#71717a"
                        style={{ fontSize: '12px' }}
                    />
                    <Tooltip content={<CustomTooltip />} cursor={{ fill: '#3f3f46' }} />
                    <Bar
                        dataKey="value"
                        fill="url(#colorGradient)"
                        radius={[8, 8, 0, 0]}
                    />
                    <defs>
                        <linearGradient id="colorGradient" x1="0" y1="0" x2="0" y2="1">
                            <stop offset="0%" stopColor="#a855f7" stopOpacity={1} />
                            <stop offset="100%" stopColor="#ef4444" stopOpacity={1} />
                        </linearGradient>
                    </defs>
                </BarChart>
            </ResponsiveContainer>

            <div className="mt-4 grid grid-cols-3 gap-2 text-center text-sm">
                <div>
                    <div className="text-dark-400">1 min</div>
                    <div className="text-purple-500 font-bold">{loadData?.['1min'].toFixed(2)}</div>
                </div>
                <div>
                    <div className="text-dark-400">5 min</div>
                    <div className="text-purple-500 font-bold">{loadData?.['5min'].toFixed(2)}</div>
                </div>
                <div>
                    <div className="text-dark-400">15 min</div>
                    <div className="text-purple-500 font-bold">{loadData?.['15min'].toFixed(2)}</div>
                </div>
            </div>
        </div>
    );
}

export default LoadAverageChart;
