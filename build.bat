@echo off
setlocal

echo Building Windows System Monitor...

if not exist "build" mkdir build
if not exist "data" mkdir data

cl /nologo /W4 /O2 /Fe:build\monitor.exe ^
   src\main.c ^
   src\monitor.c ^
   src\storage.c ^
   src\http_server.c ^
   src\hash_table.c ^
   src\utils.c ^
   /link ws2_32.lib user32.lib

if %ERRORLEVEL% EQU 0 (
    echo Build successful: build\monitor.exe
) else (
    echo Build failed!
    exit /b 1
)
