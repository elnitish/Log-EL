import { useState, useEffect } from 'react';
import { PieChart, Pie, Cell, ResponsiveContainer } from 'recharts';
import { formatBytes } from '../../utils/formatters';

function MemoryGauge({ data }) {
    const [animatedValue, setAnimatedValue] = useState(0);

    const memData = data?.system?.data?.memory;
    const totalKB = memData?.total_kb || 0;
    const usedKB = memData?.used_kb || 0;
    const usedPercent = totalKB > 0 ? (usedKB / totalKB) * 100 : 0;

    useEffect(() => {
        // Animate the gauge
        const timer = setTimeout(() => {
            setAnimatedValue(usedPercent);
        }, 100);
        return () => clearTimeout(timer);
    }, [usedPercent]);

    const chartData = [
        { name: 'Used', value: animatedValue },
        { name: 'Free', value: 100 - animatedValue },
    ];

    const COLORS = ['#a855f7', '#27272a']; // purple-500, dark-100

    return (
        <div className="stat-card">
            <h3 className="text-lg font-semibold text-dark-600 mb-4">Memory Usage</h3>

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
                    <span className="text-dark-400">Total:</span>
                    <span className="text-dark-600 font-semibold">{formatBytes(totalKB)}</span>
                </div>
                <div className="flex justify-between">
                    <span className="text-dark-400">Used:</span>
                    <span className="text-purple-500 font-semibold">{formatBytes(usedKB)}</span>
                </div>
                <div className="flex justify-between">
                    <span className="text-dark-400">Available:</span>
                    <span className="text-dark-500 font-semibold">{formatBytes(memData?.available_kb)}</span>
                </div>
                <div className="flex justify-between">
                    <span className="text-dark-400">Cached:</span>
                    <span className="text-dark-500 font-semibold">{formatBytes(memData?.cached_kb)}</span>
                </div>
            </div>
        </div>
    );
}

export default MemoryGauge;
