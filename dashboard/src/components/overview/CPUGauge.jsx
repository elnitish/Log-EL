import { useState, useEffect } from 'react';
import { PieChart, Pie, Cell, ResponsiveContainer } from 'recharts';

function CPUGauge({ data }) {
    const [animatedValue, setAnimatedValue] = useState(0);

    const cpuData = data?.system?.data?.cpu_total;
    const usedPercent = cpuData ? (cpuData.user_pct + cpuData.system_pct) : 0;
    const idlePercent = cpuData ? cpuData.idle_pct : 100;

    useEffect(() => {
        // Animate the gauge
        const timer = setTimeout(() => {
            setAnimatedValue(usedPercent);
        }, 100);
        return () => clearTimeout(timer);
    }, [usedPercent]);

    const chartData = [
        { name: 'Used', value: animatedValue },
        { name: 'Idle', value: 100 - animatedValue },
    ];

    const COLORS = ['#ef4444', '#27272a']; // red-500, dark-100

    return (
        <div className="stat-card">
            <h3 className="text-lg font-semibold text-dark-600 mb-4">CPU Usage</h3>

            <div className="relative">
                <ResponsiveContainer width="100%" height={200}>
                    <PieChart>
                        <Pie
                            data={chartData}
                            cx="50%"
                            cy="50%"
                            startAngle={180}
                            endAngle={0}
                            innerRadius={60}
                            outerRadius={80}
                            paddingAngle={0}
                            dataKey="value"
                        >
                            {chartData.map((entry, index) => (
                                <Cell key={`cell-${index}`} fill={COLORS[index]} />
                            ))}
                        </Pie>
                    </PieChart>
                </ResponsiveContainer>

                {/* Center Text */}
                <div className="absolute inset-0 flex items-center justify-center pb-8">
                    <div className="text-center">
                        <div className="text-4xl font-bold gradient-text">
                            {usedPercent.toFixed(1)}%
                        </div>
                        <div className="text-sm text-dark-400 mt-1">Used</div>
                    </div>
                </div>
            </div>

            {/* Details */}
            <div className="mt-4 space-y-2 text-sm">
                <div className="flex justify-between">
                    <span className="text-dark-400">User:</span>
                    <span className="text-purple-500 font-semibold">{cpuData?.user_pct.toFixed(1)}%</span>
                </div>
                <div className="flex justify-between">
                    <span className="text-dark-400">System:</span>
                    <span className="text-primary-500 font-semibold">{cpuData?.system_pct.toFixed(1)}%</span>
                </div>
                <div className="flex justify-between">
                    <span className="text-dark-400">Idle:</span>
                    <span className="text-dark-500 font-semibold">{cpuData?.idle_pct.toFixed(1)}%</span>
                </div>
            </div>
        </div>
    );
}

export default CPUGauge;
