import { HardDrive } from 'lucide-react';
import { formatBytes } from '../../utils/formatters';

function SwapCards({ data }) {
    const swap = data?.system?.data?.swap;

    const totalKB = swap?.total_kb || 0;
    const usedKB = swap?.used_kb || 0;
    const freeKB = swap?.free_kb || 0;
    const usedPercent = totalKB > 0 ? (usedKB / totalKB) * 100 : 0;

    const cards = [
        { label: 'Total', value: formatBytes(totalKB), color: 'text-dark-600' },
        { label: 'Used', value: formatBytes(usedKB), color: 'text-primary-500', percent: usedPercent },
        { label: 'Free', value: formatBytes(freeKB), color: 'text-purple-500' },
    ];

    return (
        <div className="card p-6">
            <div className="flex items-center gap-2 mb-4">
                <HardDrive className="w-5 h-5 text-purple-500" />
                <h3 className="text-lg font-semibold text-dark-600">Swap Memory</h3>
            </div>

            <div className="grid grid-cols-3 gap-4">
                {cards.map((card, index) => (
                    <div key={index} className="text-center">
                        <div className="text-xs text-dark-400 uppercase tracking-wide mb-2">
                            {card.label}
                        </div>
                        <div className={`text-2xl font-bold ${card.color}`}>
                            {card.value}
                        </div>
                        {card.percent !== undefined && (
                            <div className="text-xs text-dark-400 mt-1">
                                {card.percent.toFixed(1)}%
                            </div>
                        )}
                    </div>
                ))}
            </div>

            {/* Progress Bar */}
            <div className="mt-4">
                <div className="h-2 bg-dark-200 rounded-full overflow-hidden">
                    <div
                        className="h-full bg-gradient-to-r from-primary-600 to-purple-600 transition-all duration-500"
                        style={{ width: `${usedPercent}%` }}
                    />
                </div>
            </div>
        </div>
    );
}

export default SwapCards;
