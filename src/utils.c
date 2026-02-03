#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

ULONGLONG get_current_time_ms(void) {
    return GetTickCount64();
}

ULONGLONG get_wall_clock_ms(void) {
    FILETIME ft;
    ULARGE_INTEGER uli;
    GetSystemTimeAsFileTime(&ft);
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return (uli.QuadPart - 116444736000000000ULL) / 10000;
}

char* json_escape_string(const char* input) {
    if (!input) return NULL;

    size_t len = strlen(input);
    size_t escaped_len = 0;

    for (size_t i = 0; i < len; i++) {
        char c = input[i];
        if (c == '\\' || c == '"' || c == '\n' || c == '\r' || c == '\t') {
            escaped_len += 2;
        } else {
            escaped_len += 1;
        }
    }

    char* output = (char*)malloc(escaped_len + 1);
    if (!output) return NULL;

    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        char c = input[i];
        switch (c) {
            case '\\': output[j++] = '\\'; output[j++] = '\\'; break;
            case '"':  output[j++] = '\\'; output[j++] = '"';  break;
            case '\n': output[j++] = '\\'; output[j++] = 'n';  break;
            case '\r': output[j++] = '\\'; output[j++] = 'r';  break;
            case '\t': output[j++] = '\\'; output[j++] = 't';  break;
            default:   output[j++] = c; break;
        }
    }
    output[j] = '\0';

    return output;
}

void safe_strcpy(char* dest, size_t dest_size, const char* src) {
    if (!dest || dest_size == 0) return;
    if (!src) {
        dest[0] = '\0';
        return;
    }
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

BOOL file_exists(const char* path) {
    DWORD attrib = GetFileAttributesA(path);
    return (attrib != INVALID_FILE_ATTRIBUTES && !(attrib & FILE_ATTRIBUTE_DIRECTORY));
}

char* read_file(const char* path, DWORD* size_out) {
    HANDLE hFile = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return NULL;
    }

    DWORD size = GetFileSize(hFile, NULL);
    if (size == INVALID_FILE_SIZE || size > MAX_JSON_SIZE) {
        CloseHandle(hFile);
        return NULL;
    }

    char* buffer = (char*)malloc(size + 1);
    if (!buffer) {
        CloseHandle(hFile);
        return NULL;
    }

    DWORD bytes_read;
    if (!ReadFile(hFile, buffer, size, &bytes_read, NULL) || bytes_read != size) {
        free(buffer);
        CloseHandle(hFile);
        return NULL;
    }

    buffer[size] = '\0';
    CloseHandle(hFile);

    if (size_out) {
        *size_out = size;
    }
    return buffer;
}

BOOL write_file_atomic(const char* path, const char* data, DWORD size) {
    char temp_path[MAX_PATH];
    snprintf(temp_path, MAX_PATH, "%s.tmp", path);

    HANDLE hFile = CreateFileA(temp_path, GENERIC_WRITE, 0, NULL,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return FALSE;
    }

    DWORD bytes_written;
    BOOL success = WriteFile(hFile, data, size, &bytes_written, NULL);
    if (!success || bytes_written != size) {
        CloseHandle(hFile);
        DeleteFileA(temp_path);
        return FALSE;
    }

    FlushFileBuffers(hFile);
    CloseHandle(hFile);

    if (!MoveFileExA(temp_path, path, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileA(temp_path);
        return FALSE;
    }

    return TRUE;
}

BOOL ensure_directory_exists(const char* path) {
    DWORD attrib = GetFileAttributesA(path);
    if (attrib != INVALID_FILE_ATTRIBUTES) {
        return (attrib & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
    return CreateDirectoryA(path, NULL);
}
