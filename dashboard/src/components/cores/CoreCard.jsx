import { LineChart, Line, ResponsiveContainer } from 'recharts';

function CoreCard({ coreData, history }) {
    const coreId = coreData?.core_id ?? 0;
    const userPct = coreData?.user_pct ?? 0;
    const systemPct = coreData?.system_pct ?? 0;
    const idlePct = coreData?.idle_pct ?? 0;
    const usedPct = userPct + systemPct;

    // Get history for this specific core
    const coreHistory = history.map((sample) => {
        const cores = sample.data.system?.data?.cpu_cores || [];
        const core = cores.find(c => c.core_id === coreId) || {};
        return {
            value: (core.user_pct || 0) + (core.system_pct || 0),
        };
    }).slice(-20); // Last 20 samples for sparkline

    const hasData = usedPct > 0.1;

    return (
        <div className="stat-card">
            <div className="flex items-center justify-between mb-3">
                <h4 className="text-sm font-semibold text-dark-600">Core {coreId}</h4>
                <div className={`text-lg font-bold ${usedPct > 75 ? 'text-primary-500' : usedPct > 50 ? 'text-purple-500' : 'text-dark-500'}`}>
                    {usedPct.toFixed(1)}%
                </div>
            </div>

            {hasData ? (
                <>
                    {/* Sparkline */}
                    <div className="mb-3">
                        <ResponsiveContainer width="100%" height={60}>
                            <LineChart data={coreHistory}>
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

                    {/* Details */}
                    <div className="space-y-1 text-xs">
                        <div className="flex justify-between">
                            <span className="text-dark-400">User:</span>
                            <span className="text-purple-500 font-semibold">{userPct.toFixed(1)}%</span>
                        </div>
                        <div className="flex justify-between">
                            <span className="text-dark-400">System:</span>
                            <span className="text-primary-500 font-semibold">{systemPct.toFixed(1)}%</span>
                        </div>
                        <div className="flex justify-between">
                            <span className="text-dark-400">Idle:</span>
                            <span className="text-dark-500 font-semibold">{idlePct.toFixed(1)}%</span>
                        </div>
                    </div>
                </>
            ) : (
                <div className="text-center py-6 text-dark-400 text-sm">
                    No data / Idle
                </div>
            )}
        </div>
    );
}

export default CoreCard;
