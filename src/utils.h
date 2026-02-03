#ifndef UTILS_H
#define UTILS_H

#include "config.h"

ULONGLONG get_current_time_ms(void);
ULONGLONG get_wall_clock_ms(void);

char* json_escape_string(const char* input);
void safe_strcpy(char* dest, size_t dest_size, const char* src);

BOOL file_exists(const char* path);
char* read_file(const char* path, DWORD* size_out);
BOOL write_file_atomic(const char* path, const char* data, DWORD size);

BOOL ensure_directory_exists(const char* path);

#endif
