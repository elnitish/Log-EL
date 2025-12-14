import { useState, useEffect } from 'react';
import { LogOut, Activity } from 'lucide-react';
import Sidebar from './Sidebar';
import Overview from '../pages/Overview';
import SystemMetrics from '../pages/SystemMetrics';
import CPUCores from '../pages/CPUCores';
import Processes from '../pages/Processes';
import Health from '../pages/Health';
import dataPoller from '../services/dataPoller';

function Layout({ onLogout }) {
    const [currentPage, setCurrentPage] = useState('overview');
    const [lastUpdate, setLastUpdate] = useState(null);

    useEffect(() => {
        // Start data polling
        dataPoller.start();

        // Subscribe to updates
        const unsubscribe = dataPoller.subscribe((sample) => {
            setLastUpdate(sample.timestamp);
        });

        // Cleanup
        return () => {
            unsubscribe();
            dataPoller.stop();
        };
    }, []);

    const renderPage = () => {
        switch (currentPage) {
            case 'overview':
                return <Overview />;
            case 'system':
                return <SystemMetrics />;
            case 'cores':
                return <CPUCores />;
            case 'processes':
                return <Processes />;
            case 'health':
                return <Health />;
            default:
                return <Overview />;
        }
    };

    return (
        <div className="min-h-screen bg-black flex">
            {/* Sidebar */}
            <Sidebar currentPage={currentPage} onPageChange={setCurrentPage} />

            {/* Main Content */}
            <div className="flex-1 flex flex-col">
                {/* Top Bar */}
                <header className="bg-dark-100 border-b border-dark-200 px-6 py-4">
                    <div className="flex items-center justify-between">
                        <div className="flex items-center gap-4">
                            <div className="flex items-center gap-2">
                                <Activity className="w-6 h-6 text-purple-500 animate-pulse" />
                                <h1 className="text-xl font-bold gradient-text">Logel Dashboard</h1>
                            </div>
                            {lastUpdate && (
                                <div className="flex items-center gap-2 text-sm text-dark-400">
                                    <div className="w-2 h-2 bg-green-500 rounded-full animate-pulse"></div>
                                    <span>Live</span>
                                </div>
                            )}
                        </div>

                        <button
                            onClick={onLogout}
                            className="flex items-center gap-2 px-4 py-2 bg-dark-200 hover:bg-dark-300 rounded-lg transition-colors text-dark-600 hover:text-primary-500"
                        >
                            <LogOut className="w-4 h-4" />
                            <span className="text-sm font-medium">Logout</span>
                        </button>
                    </div>
                </header>

                {/* Page Content */}
                <main className="flex-1 overflow-auto p-6">
                    {renderPage()}
                </main>
            </div>
        </div>
    );
}

export default Layout;
