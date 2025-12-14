import { LineChart, Line, ResponsiveContainer } from 'recharts';

function LoadSparkline({ history }) {
    const chartData = history.map((sample) => ({
        value: sample.data.system?.data?.load_average?.load_1m || 0,
    }));

    const currentLoad = chartData[chartData.length - 1]?.value || 0;

    return (
        <div className="card p-6">
            <h3 className="text-lg font-semibold text-dark-600 mb-4">1-Minute Load Average</h3>

            <div className="flex items-center gap-6">
                <div>
                    <div className="text-4xl font-bold gradient-text">
                        {currentLoad.toFixed(2)}
                    </div>
                    <div className="text-sm text-dark-400 mt-1">Current Load</div>
                </div>

                <div className="flex-1">
                    <ResponsiveContainer width="100%" height={80}>
                        <LineChart data={chartData}>
                            <Line
                                type="monotone"
                                dataKey="value"
                                stroke="#a855f7"
                                strokeWidth={2}
                                dot={false}
                                isAnimationActive={true}
                            />
                        </LineChart>
                    </ResponsiveContainer>
                </div>
            </div>
        </div>
    );
}

export default LoadSparkline;
