import { LayoutDashboard, Activity, Cpu, List, Heart } from 'lucide-react';

const menuItems = [
    { id: 'overview', label: 'Overview', icon: LayoutDashboard },
    { id: 'system', label: 'System Metrics', icon: Activity },
    { id: 'cores', label: 'CPU Cores', icon: Cpu },
    { id: 'processes', label: 'Processes', icon: List },
    { id: 'health', label: 'Health', icon: Heart },
];

function Sidebar({ currentPage, onPageChange }) {
    return (
        <aside className="w-64 bg-dark-100 border-r border-dark-200 flex flex-col">
            {/* Logo */}
            <div className="p-6 border-b border-dark-200">
                <div className="flex items-center gap-3">
                    <div className="p-2 bg-gradient-to-br from-primary-600 to-purple-600 rounded-lg shadow-lg shadow-purple-900/50">
                        <svg className="w-6 h-6 text-white" fill="none" stroke="currentColor" viewBox="0 0 24 24">
                            <path strokeLinecap="round" strokeLinejoin="round" strokeWidth={2} d="M9.75 17L9 20l-1 1h8l-1-1-.75-3M3 13h18M5 17h14a2 2 0 002-2V5a2 2 0 00-2-2H5a2 2 0 00-2 2v10a2 2 0 002 2z" />
                        </svg>
                    </div>
                    <div>
                        <h2 className="font-bold text-lg gradient-text">Logel</h2>
                        <p className="text-xs text-dark-400">VM Monitor</p>
                    </div>
                </div>
            </div>

            {/* Navigation */}
            <nav className="flex-1 p-4 space-y-2">
                {menuItems.map((item) => {
                    const Icon = item.icon;
                    const isActive = currentPage === item.id;

                    return (
                        <button
                            key={item.id}
                            onClick={() => onPageChange(item.id)}
                            className={`
                w-full flex items-center gap-3 px-4 py-3 rounded-lg transition-all duration-300
                ${isActive
                                    ? 'bg-gradient-to-r from-primary-600 to-purple-600 text-white shadow-lg shadow-purple-900/50'
                                    : 'text-dark-500 hover:bg-dark-200 hover:text-dark-700'
                                }
              `}
                        >
                            <Icon className="w-5 h-5" />
                            <span className="font-medium">{item.label}</span>
                        </button>
                    );
                })}
            </nav>

            {/* Footer */}
            <div className="p-4 border-t border-dark-200">
                <div className="text-xs text-dark-400 text-center">
                    <p>Version 1.0.0</p>
                    <p className="mt-1">© 2024 Logel</p>
                </div>
            </div>
        </aside>
    );
}

export default Sidebar;
