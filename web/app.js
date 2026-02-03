let barChart = null;
let pieChart = null;
let currentData = null;

const colors = [
    '#3498db', '#2ecc71', '#e74c3c', '#f39c12', '#9b59b6',
    '#1abc9c', '#e67e22', '#34495e', '#16a085', '#c0392b'
];

function formatDuration(ms) {
    const seconds = Math.floor(ms / 1000);
    const minutes = Math.floor(seconds / 60);
    const hours = Math.floor(minutes / 60);
    const days = Math.floor(hours / 24);

    if (days > 0) {
        return `${days}d ${hours % 24}h ${minutes % 60}m`;
    } else if (hours > 0) {
        return `${hours}h ${minutes % 60}m`;
    } else if (minutes > 0) {
        return `${minutes}m ${seconds % 60}s`;
    }
    return `${seconds}s`;
}

function getAppName(path) {
    if (path.startsWith('[UWP]')) {
        return path.substring(6).trim();
    }
    if (path.startsWith('[PID:')) {
        return path;
    }
    const parts = path.split('\\');
    const filename = parts[parts.length - 1];
    return filename.replace('.exe', '').replace('.EXE', '');
}

async function fetchUsageData() {
    try {
        const response = await fetch('/api/usage');
        if (!response.ok) throw new Error('Failed to fetch');
        return await response.json();
    } catch (error) {
        console.error('Error fetching usage data:', error);
        return null;
    }
}

function updateSummary(data) {
    const totalMs = data.applications.reduce((sum, app) => sum + app.total_active_ms, 0);
    document.getElementById('total-time').textContent = formatDuration(totalMs);
    document.getElementById('app-count').textContent = data.applications.length;
    document.getElementById('last-update').textContent = new Date().toLocaleTimeString();
}

function updateBarChart(apps) {
    const ctx = document.getElementById('barChart').getContext('2d');
    const labels = apps.map(app => getAppName(app.exe_path));
    const values = apps.map(app => app.total_active_ms / 60000);

    if (barChart) {
        barChart.data.labels = labels;
        barChart.data.datasets[0].data = values;
        barChart.update();
    } else {
        barChart = new Chart(ctx, {
            type: 'bar',
            data: {
                labels: labels,
                datasets: [{
                    label: 'Minutes',
                    data: values,
                    backgroundColor: colors,
                    borderRadius: 4
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: true,
                plugins: {
                    legend: { display: false }
                },
                scales: {
                    y: {
                        beginAtZero: true,
                        title: { display: true, text: 'Minutes' }
                    }
                }
            }
        });
    }
}

function updatePieChart(apps) {
    const ctx = document.getElementById('pieChart').getContext('2d');
    const total = apps.reduce((sum, app) => sum + app.total_active_ms, 0);
    const labels = apps.map(app => getAppName(app.exe_path));
    const values = apps.map(app => app.total_active_ms);

    if (pieChart) {
        pieChart.data.labels = labels;
        pieChart.data.datasets[0].data = values;
        pieChart.update();
    } else {
        pieChart = new Chart(ctx, {
            type: 'doughnut',
            data: {
                labels: labels,
                datasets: [{
                    data: values,
                    backgroundColor: colors
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: true,
                plugins: {
                    legend: {
                        position: 'right',
                        labels: { boxWidth: 12 }
                    },
                    tooltip: {
                        callbacks: {
                            label: function(context) {
                                const pct = ((context.raw / total) * 100).toFixed(1);
                                return `${context.label}: ${formatDuration(context.raw)} (${pct}%)`;
                            }
                        }
                    }
                }
            }
        });
    }
}

function updateTable(apps) {
    const tbody = document.querySelector('#usage-table tbody');
    const total = apps.reduce((sum, app) => sum + app.total_active_ms, 0);
    const searchTerm = document.getElementById('search').value.toLowerCase();

    const filtered = apps.filter(app => {
        const name = getAppName(app.exe_path).toLowerCase();
        const path = app.exe_path.toLowerCase();
        return name.includes(searchTerm) || path.includes(searchTerm);
    });

    const sortBy = document.getElementById('sort-by').value;
    filtered.sort((a, b) => {
        switch (sortBy) {
            case 'time-asc':
                return a.total_active_ms - b.total_active_ms;
            case 'name-asc':
                return getAppName(a.exe_path).localeCompare(getAppName(b.exe_path));
            case 'name-desc':
                return getAppName(b.exe_path).localeCompare(getAppName(a.exe_path));
            default:
                return b.total_active_ms - a.total_active_ms;
        }
    });

    tbody.innerHTML = filtered.map(app => {
        const name = getAppName(app.exe_path);
        const time = formatDuration(app.total_active_ms);
        const pct = total > 0 ? ((app.total_active_ms / total) * 100).toFixed(1) : '0.0';
        return `<tr>
            <td title="${app.exe_path}">${name}</td>
            <td>${time}</td>
            <td>${pct}%</td>
        </tr>`;
    }).join('');
}

function updateUI(data) {
    if (!data || !data.applications) return;

    currentData = data;

    const sorted = [...data.applications].sort((a, b) =>
        b.total_active_ms - a.total_active_ms
    );

    updateSummary(data);
    updateBarChart(sorted.slice(0, 10));
    updatePieChart(sorted.slice(0, 5));
    updateTable(sorted);
}

async function refresh() {
    const data = await fetchUsageData();
    if (data) {
        updateUI(data);
    }
}

document.getElementById('search').addEventListener('input', () => {
    if (currentData) updateTable(currentData.applications);
});

document.getElementById('sort-by').addEventListener('change', () => {
    if (currentData) updateTable(currentData.applications);
});

refresh();
setInterval(refresh, 5000);
