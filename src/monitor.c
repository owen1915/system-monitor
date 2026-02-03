#include "monitor.h"
#include "storage.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

volatile BOOL g_running = TRUE;
HashTable g_usage_table;

static char g_last_exe_path[MAX_PATH] = {0};
static ULONGLONG g_last_switch_time = 0;

BOOL monitor_init(void) {
    hashtable_init(&g_usage_table);
    g_last_exe_path[0] = '\0';
    g_last_switch_time = get_current_time_ms();
    return TRUE;
}

void monitor_cleanup(void) {
    hashtable_destroy(&g_usage_table);
}

BOOL get_foreground_app_path(char* path_out, DWORD path_size) {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) {
        return FALSE;
    }

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) {
        return FALSE;
    }

    HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProcess) {
        snprintf(path_out, path_size, "[PID:%lu]", pid);
        return TRUE;
    }

    DWORD size = path_size;
    BOOL result = QueryFullProcessImageNameA(hProcess, 0, path_out, &size);
    CloseHandle(hProcess);

    if (!result) {
        snprintf(path_out, path_size, "[PID:%lu]", pid);
        return TRUE;
    }

    if (strstr(path_out, "ApplicationFrameHost.exe")) {
        char title[256] = {0};
        GetWindowTextA(hwnd, title, sizeof(title));
        if (title[0]) {
            snprintf(path_out, path_size, "[UWP] %s", title);
        }
    }

    return TRUE;
}

void update_app_usage(const char* exe_path, ULONGLONG elapsed_ms) {
    if (!exe_path || exe_path[0] == '\0' || elapsed_ms == 0) {
        return;
    }

    hashtable_lock(&g_usage_table);

    AppUsage* entry = hashtable_get_or_create(&g_usage_table, exe_path);
    if (entry) {
        entry->total_active_ms += elapsed_ms;
        entry->last_seen_timestamp = get_wall_clock_ms();
    }

    hashtable_unlock(&g_usage_table);
}

void monitor_run(void) {
    ULONGLONG last_save_time = get_current_time_ms();

    printf("Monitor started. Press Ctrl+C to stop.\n");
    printf("Web dashboard: http://localhost:%d\n\n", HTTP_PORT);

    while (g_running) {
        char current_exe[MAX_PATH] = {0};
        ULONGLONG now = get_current_time_ms();

        if (get_foreground_app_path(current_exe, MAX_PATH)) {
            if (_stricmp(current_exe, g_last_exe_path) != 0) {
                if (g_last_exe_path[0] != '\0') {
                    ULONGLONG elapsed = now - g_last_switch_time;
                    update_app_usage(g_last_exe_path, elapsed);
                }
                safe_strcpy(g_last_exe_path, MAX_PATH, current_exe);
                g_last_switch_time = now;
            }
        }

        if (now - last_save_time >= SAVE_INTERVAL_MS) {
            storage_save(&g_usage_table, USAGE_FILE_PATH);
            last_save_time = now;
        }

        Sleep(POLL_INTERVAL_MS);
    }

    if (g_last_exe_path[0] != '\0') {
        ULONGLONG elapsed = get_current_time_ms() - g_last_switch_time;
        update_app_usage(g_last_exe_path, elapsed);
    }

    printf("\nShutting down...\n");
}
