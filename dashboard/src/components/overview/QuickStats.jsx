import { Server, Cpu, HardDrive, Activity, Clock, Shield } from 'lucide-react';
import { formatUptime } from '../../utils/formatters';

function QuickStats({ data }) {
    const system = data?.system; // Top level system object
    const health = data?.health; // Top level health object
    const processes = data?.processes; // Top level processes object

    // System data is nested in .data by default in http_server.c
    const sysData = system?.data;

    const stats = [
        {
            icon: Server,
            label: 'Hostname',
            value: sysData?.hostname || 'N/A',
            color: 'text-purple-500',
        },
        {
            icon: Cpu,
            label: 'Kernel',
            value: sysData?.kernel_version?.split('-')[0] || 'N/A',
            color: 'text-primary-500',
        },
        {
            icon: HardDrive,
            label: 'OS Version',
            value: sysData?.os_version?.split(' ').slice(0, 2).join(' ') || 'N/A',
            color: 'text-purple-500',
        },
        {
            icon: Activity,
            label: 'Processes',
            value: processes?.data?.count || sysData?.num_processes || 0,
            color: 'text-primary-500',
        },
        {
            icon: Clock,
            label: 'Uptime',
            value: formatUptime(sysData?.uptime_seconds),
            color: 'text-purple-500',
        },
        {
            icon: Shield,
            label: 'Permission',
            value: health?.permission || 'N/A',
            color: 'text-primary-500',
        },
    ];

    return (
        <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4">
            {stats.map((stat, index) => {
                const Icon = stat.icon;
                return (
                    <div key={index} className="stat-card">
                        <div className="flex items-start gap-3">
                            <div className={`p-2 rounded-lg bg-dark-200 ${stat.color}`}>
                                <Icon className="w-5 h-5" />
                            </div>
                            <div className="flex-1 min-w-0">
                                <div className="text-xs text-dark-400 uppercase tracking-wide mb-1">
                                    {stat.label}
                                </div>
                                <div className="text-lg font-bold text-dark-700 truncate">
                                    {stat.value}
                                </div>
                            </div>
                        </div>
                    </div>
                );
            })}
        </div>
    );
}

export default QuickStats;
