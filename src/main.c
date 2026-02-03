#include "config.h"
#include "monitor.h"
#include "storage.h"
#include "http_server.h"
#include "utils.h"
#include <stdio.h>

static HttpServer g_http_server = {0};

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            g_running = FALSE;
            return TRUE;
    }
    return FALSE;
}

int main(int argc, char* argv[]) {
    printf("Windows System Monitor v1.0\n");
    printf("===========================\n\n");

    if (!monitor_init()) {
        printf("Failed to initialize monitor\n");
        return 1;
    }

    if (!storage_load(&g_usage_table, USAGE_FILE_PATH)) {
        printf("Warning: Could not load existing usage data\n");
    } else if (file_exists(USAGE_FILE_PATH)) {
        printf("Loaded existing usage data from %s\n", USAGE_FILE_PATH);
    }

    if (!http_server_start(&g_http_server, &g_usage_table, HTTP_PORT)) {
        printf("Failed to start HTTP server on port %d\n", HTTP_PORT);
        monitor_cleanup();
        return 1;
    }

    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    monitor_run();

    printf("Saving final usage data...\n");
    if (storage_save(&g_usage_table, USAGE_FILE_PATH)) {
        printf("Usage data saved to %s\n", USAGE_FILE_PATH);
    } else {
        printf("Warning: Failed to save usage data\n");
    }

    http_server_stop(&g_http_server);
    monitor_cleanup();

    printf("Goodbye!\n");
    return 0;
}
