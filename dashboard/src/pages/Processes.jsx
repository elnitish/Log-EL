import { useState, useEffect } from 'react';
import dataPoller from '../services/dataPoller';
import ProcessTable from '../components/processes/ProcessTable';

function Processes() {
    const [currentData, setCurrentData] = useState(null);

    useEffect(() => {
        const unsubscribe = dataPoller.subscribe((sample) => {
            setCurrentData(sample.data);
        });

        return () => unsubscribe();
    }, []);

    if (!currentData) {
        return (
            <div className="flex items-center justify-center h-64">
                <div className="text-center">
                    <div className="w-12 h-12 border-4 border-purple-600 border-t-transparent rounded-full animate-spin mx-auto mb-4"></div>
                    <p className="text-dark-400">Loading processes...</p>
                </div>
            </div>
        );
    }

    return (
        <div className="space-y-6">
            {/* Page Header */}
            <div>
                <h2 className="text-2xl font-bold gradient-text mb-2">Processes</h2>
                <p className="text-dark-400">Real-time process monitoring and management</p>
            </div>

            {/* Process Table */}
            <ProcessTable data={currentData} />
        </div>
    );
}

export default Processes;
