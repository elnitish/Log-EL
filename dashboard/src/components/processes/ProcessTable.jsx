import { useState, useMemo } from 'react';
import { Search, ArrowUp, ArrowDown, Minus } from 'lucide-react';
import { formatBytes, formatProcessState, truncate } from '../../utils/formatters';

function ProcessTable({ data }) {
    const [searchTerm, setSearchTerm] = useState('');
    const [sortBy, setSortBy] = useState('cpu');
    const [sortOrder, setSortOrder] = useState('desc');

    const processes = data?.processes?.processes || [];

    // Filter and sort processes
    const filteredProcesses = useMemo(() => {
        let filtered = processes.filter(proc => {
            const search = searchTerm.toLowerCase();
            return (
                proc.name?.toLowerCase().includes(search) ||
                proc.pid?.toString().includes(search) ||
                proc.cmdline?.toLowerCase().includes(search)
            );
        });

        // Sort
        filtered.sort((a, b) => {
            let aVal, bVal;

            switch (sortBy) {
                case 'cpu':
                    aVal = a.cpu_percent || 0;
                    bVal = b.cpu_percent || 0;
                    break;
                case 'memory':
                    aVal = a.mem_kb || 0;
                    bVal = b.mem_kb || 0;
                    break;
                case 'pid':
                    aVal = a.pid || 0;
                    bVal = b.pid || 0;
                    break;
                case 'name':
                    aVal = a.name || '';
                    bVal = b.name || '';
                    break;
                default:
                    return 0;
            }

            if (sortOrder === 'asc') {
                return aVal > bVal ? 1 : -1;
            } else {
                return aVal < bVal ? 1 : -1;
            }
        });

        return filtered;
    }, [processes, searchTerm, sortBy, sortOrder]);

    const handleSort = (column) => {
        if (sortBy === column) {
            setSortOrder(sortOrder === 'asc' ? 'desc' : 'asc');
        } else {
            setSortBy(column);
            setSortOrder('desc');
        }
    };

    const SortIcon = ({ column }) => {
        if (sortBy !== column) return <Minus className="w-4 h-4 text-dark-300" />;
        return sortOrder === 'asc' ?
            <ArrowUp className="w-4 h-4 text-purple-500" /> :
            <ArrowDown className="w-4 h-4 text-purple-500" />;
    };

    const getCPUColor = (pct) => {
        if (pct > 50) return 'text-primary-500 font-bold';
        if (pct > 25) return 'text-purple-500 font-semibold';
        return 'text-dark-500';
    };

    const getMemoryColor = (kb) => {
        if (kb > 1024 * 1024) return 'text-primary-500 font-bold'; // > 1GB
        if (kb > 512 * 1024) return 'text-purple-500 font-semibold'; // > 512MB
        return 'text-dark-500';
    };

    return (
        <div className="card p-6">
            {/* Search Bar */}
            <div className="mb-4">
                <div className="relative">
                    <Search className="absolute left-3 top-1/2 transform -translate-y-1/2 w-5 h-5 text-dark-400" />
                    <input
                        type="text"
                        placeholder="Search by PID, name, or command..."
                        value={searchTerm}
                        onChange={(e) => setSearchTerm(e.target.value)}
                        className="input-field pl-10"
                    />
                </div>
                <div className="mt-2 text-sm text-dark-400">
                    Showing {filteredProcesses.length} of {processes.length} processes
                </div>
            </div>

            {/* Table */}
            <div className="overflow-x-auto">
                <table className="w-full text-sm">
                    <thead>
                        <tr className="border-b border-dark-200">
                            <th
                                className="text-left py-3 px-2 cursor-pointer hover:text-purple-500 transition-colors"
                                onClick={() => handleSort('pid')}
                            >
                                <div className="flex items-center gap-2">
                                    <span>PID</span>
                                    <SortIcon column="pid" />
                                </div>
                            </th>
                            <th
                                className="text-left py-3 px-2 cursor-pointer hover:text-purple-500 transition-colors"
                                onClick={() => handleSort('name')}
                            >
                                <div className="flex items-center gap-2">
                                    <span>Name</span>
                                    <SortIcon column="name" />
                                </div>
                            </th>
                            <th className="text-left py-3 px-2">Command</th>
                            <th
                                className="text-right py-3 px-2 cursor-pointer hover:text-purple-500 transition-colors"
                                onClick={() => handleSort('cpu')}
                            >
                                <div className="flex items-center justify-end gap-2">
                                    <span>CPU %</span>
                                    <SortIcon column="cpu" />
                                </div>
                            </th>
                            <th
                                className="text-right py-3 px-2 cursor-pointer hover:text-purple-500 transition-colors"
                                onClick={() => handleSort('memory')}
                            >
                                <div className="flex items-center justify-end gap-2">
                                    <span>Memory</span>
                                    <SortIcon column="memory" />
                                </div>
                            </th>
                            <th className="text-right py-3 px-2">VSize</th>
                            <th className="text-center py-3 px-2">Threads</th>
                            <th className="text-center py-3 px-2">UID/GID</th>
                            <th className="text-center py-3 px-2">State</th>
                        </tr>
                    </thead>
                    <tbody>
                        {filteredProcesses.map((proc) => (
                            <tr
                                key={proc.pid}
                                className="border-b border-dark-100 hover:bg-dark-100 transition-colors"
                            >
                                <td className="py-3 px-2 font-mono text-purple-500">{proc.pid}</td>
                                <td className="py-3 px-2 font-semibold text-dark-600">{proc.name}</td>
                                <td className="py-3 px-2 text-dark-400 max-w-xs">
                                    <span title={proc.cmdline}>
                                        {truncate(proc.cmdline, 40)}
                                    </span>
                                </td>
                                <td className={`py-3 px-2 text-right font-mono ${getCPUColor(proc.cpu_pct)}`}>
                                    {proc.cpu_percent?.toFixed(1)}%
                                </td>
                                <td className={`py-3 px-2 text-right font-mono ${getMemoryColor(proc.rss_kb)}`}>
                                    {formatBytes(proc.mem_kb)}
                                </td>
                                <td className="py-3 px-2 text-right font-mono text-dark-400">
                                    {formatBytes(proc.vsize_kb)}
                                </td>
                                <td className="py-3 px-2 text-center font-mono text-dark-500">
                                    {proc.threads}
                                </td>
                                <td className="py-3 px-2 text-center font-mono text-dark-400">
                                    {proc.uid}/{proc.gid}
                                </td>
                                <td className="py-3 px-2 text-center">
                                    <span className="px-2 py-1 bg-dark-200 rounded text-xs font-mono">
                                        {formatProcessState(proc.state)}
                                    </span>
                                </td>
                            </tr>
                        ))}
                    </tbody>
                </table>

                {filteredProcesses.length === 0 && (
                    <div className="text-center py-12 text-dark-400">
                        No processes found
                    </div>
                )}
            </div>
        </div>
    );
}

export default ProcessTable;
