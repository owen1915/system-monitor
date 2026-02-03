#ifndef MONITOR_H
#define MONITOR_H

#include "config.h"
#include "hash_table.h"

extern volatile BOOL g_running;
extern HashTable g_usage_table;

BOOL monitor_init(void);
void monitor_run(void);
void monitor_cleanup(void);

BOOL get_foreground_app_path(char* path_out, DWORD path_size);
void update_app_usage(const char* exe_path, ULONGLONG elapsed_ms);

#endif
