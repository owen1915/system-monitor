# Windows System Monitor

A lightweight Windows application that tracks active application usage and displays statistics via a local web dashboard.

## Features

- Tracks foreground application usage time in real-time
- Polls every 200ms for accurate time tracking
- Built-in HTTP server with web dashboard
- Interactive charts (bar and pie) using Chart.js
- Search and sort applications
- Persists data to JSON file
- Auto-saves every 10 seconds
- Graceful shutdown with Ctrl+C
- Low CPU usage (<1%)

## Requirements

- Windows 10 or later
- Visual Studio 2019+ with C/C++ build tools (for compilation)
- Modern web browser (for dashboard)

## Building

### Option 1: Using Visual Studio Developer Command Prompt

1. Open "Developer Command Prompt for VS 2022" (or your VS version)
2. Navigate to the project directory
3. Run the build script:

```batch
build.bat
```

### Option 2: Manual Compilation

```batch
cl /nologo /W4 /O2 /Fe:build\monitor.exe src\main.c src\monitor.c src\storage.c src\http_server.c src\hash_table.c src\utils.c /link ws2_32.lib user32.lib
```

## Usage

1. Run the compiled executable:

```batch
build\monitor.exe
```

2. Open your web browser and navigate to:

```
http://localhost:8080
```

3. The dashboard will automatically refresh every 5 seconds, showing:
   - Total tracked time
   - Number of applications tracked
   - Bar chart of top 10 applications
   - Pie chart showing usage distribution
   - Detailed table with search and sort

4. Press `Ctrl+C` in the console to gracefully shut down. Your usage data will be saved.

## Data Storage

Usage data is stored in `data\usage.json` in the following format:

```json
{
  "version": 1,
  "last_saved": 1706900000000,
  "applications": [
    {
      "exe_path": "C:\\Windows\\explorer.exe",
      "total_active_ms": 3600000
    }
  ]
}
```

The data file is loaded on startup, allowing usage tracking to continue across sessions.

## Project Structure

```
systemsproject/
├── src/
│   ├── main.c           # Entry point
│   ├── monitor.c/h      # Foreground window tracking
│   ├── storage.c/h      # JSON persistence
│   ├── http_server.c/h  # Embedded web server
│   ├── hash_table.c/h   # Thread-safe data structure
│   ├── utils.c/h        # Utility functions
│   └── config.h         # Configuration constants
├── web/
│   ├── index.html       # Dashboard page
│   ├── style.css        # Styling
│   └── app.js           # Chart.js integration
├── data/                # Created at runtime
│   └── usage.json       # Persisted usage data
├── build/               # Compiled output
├── build.bat            # Build script
└── README.md
```

## Technical Details

- Uses Win32 APIs: `GetForegroundWindow()`, `GetWindowThreadProcessId()`, `QueryFullProcessImageNameA()`
- HTTP server built with Winsock2, runs on a separate thread
- Hash table with djb2 hashing for O(1) application lookups
- Thread-safe data access using `CRITICAL_SECTION`
- Atomic file writes to prevent data corruption

## License

MIT License
