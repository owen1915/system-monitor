#include "storage.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* buffer;
    size_t capacity;
    size_t length;
} StringBuilder;

static void sb_init(StringBuilder* sb, size_t initial_capacity) {
    sb->buffer = (char*)malloc(initial_capacity);
    sb->capacity = initial_capacity;
    sb->length = 0;
    if (sb->buffer) {
        sb->buffer[0] = '\0';
    }
}

static void sb_append(StringBuilder* sb, const char* str) {
    if (!sb->buffer || !str) return;
    size_t str_len = strlen(str);
    if (sb->length + str_len >= sb->capacity) {
        size_t new_capacity = (sb->capacity + str_len) * 2;
        char* new_buffer = (char*)realloc(sb->buffer, new_capacity);
        if (!new_buffer) return;
        sb->buffer = new_buffer;
        sb->capacity = new_capacity;
    }
    memcpy(sb->buffer + sb->length, str, str_len + 1);
    sb->length += str_len;
}

static void sb_free(StringBuilder* sb) {
    if (sb->buffer) {
        free(sb->buffer);
        sb->buffer = NULL;
    }
}

typedef struct {
    StringBuilder* sb;
    int count;
} JsonContext;

static BOOL json_entry_callback(AppUsage* entry, void* context) {
    JsonContext* ctx = (JsonContext*)context;
    char* escaped_path = json_escape_string(entry->exe_path);
    if (!escaped_path) return TRUE;

    char line[MAX_PATH + 128];
    snprintf(line, sizeof(line), "%s{\"exe_path\":\"%s\",\"total_active_ms\":%llu}",
             ctx->count > 0 ? "," : "",
             escaped_path,
             entry->total_active_ms);
    sb_append(ctx->sb, line);

    free(escaped_path);
    ctx->count++;
    return TRUE;
}

char* storage_to_json(HashTable* ht) {
    StringBuilder sb;
    sb_init(&sb, 4096);

    char header[128];
    snprintf(header, sizeof(header), "{\"version\":%d,\"last_saved\":%llu,\"applications\":[",
             JSON_VERSION, get_wall_clock_ms());
    sb_append(&sb, header);

    JsonContext ctx = {&sb, 0};

    hashtable_lock(ht);
    hashtable_foreach(ht, json_entry_callback, &ctx);
    hashtable_unlock(ht);

    sb_append(&sb, "]}");

    return sb.buffer;
}

BOOL storage_save(HashTable* ht, const char* filepath) {
    ensure_directory_exists("data");

    char* json = storage_to_json(ht);
    if (!json) {
        return FALSE;
    }

    BOOL result = write_file_atomic(filepath, json, (DWORD)strlen(json));
    free(json);

    return result;
}

static void skip_whitespace(const char** p) {
    while (**p == ' ' || **p == '\t' || **p == '\n' || **p == '\r') {
        (*p)++;
    }
}

static BOOL parse_string(const char** p, char* out, size_t out_size) {
    skip_whitespace(p);
    if (**p != '"') return FALSE;
    (*p)++;

    size_t i = 0;
    while (**p && **p != '"' && i < out_size - 1) {
        if (**p == '\\' && *(*p + 1)) {
            (*p)++;
            switch (**p) {
                case 'n': out[i++] = '\n'; break;
                case 'r': out[i++] = '\r'; break;
                case 't': out[i++] = '\t'; break;
                case '\\': out[i++] = '\\'; break;
                case '"': out[i++] = '"'; break;
                default: out[i++] = **p; break;
            }
        } else {
            out[i++] = **p;
        }
        (*p)++;
    }
    out[i] = '\0';

    if (**p == '"') (*p)++;
    return TRUE;
}

static BOOL parse_number(const char** p, ULONGLONG* out) {
    skip_whitespace(p);
    *out = 0;
    if (**p < '0' || **p > '9') return FALSE;
    while (**p >= '0' && **p <= '9') {
        *out = *out * 10 + (**p - '0');
        (*p)++;
    }
    return TRUE;
}

static BOOL find_char(const char** p, char c) {
    skip_whitespace(p);
    if (**p == c) {
        (*p)++;
        return TRUE;
    }
    return FALSE;
}

static BOOL skip_to_key(const char** p, const char* key) {
    size_t key_len = strlen(key);
    while (**p) {
        if (**p == '"') {
            const char* start = *p + 1;
            (*p)++;
            while (**p && **p != '"') (*p)++;
            if (**p == '"') {
                size_t len = *p - start;
                if (len == key_len && strncmp(start, key, key_len) == 0) {
                    (*p)++;
                    skip_whitespace(p);
                    if (**p == ':') {
                        (*p)++;
                        return TRUE;
                    }
                }
                (*p)++;
            }
        } else {
            (*p)++;
        }
    }
    return FALSE;
}

BOOL storage_load(HashTable* ht, const char* filepath) {
    if (!file_exists(filepath)) {
        return TRUE;
    }

    DWORD size;
    char* json = read_file(filepath, &size);
    if (!json) {
        return FALSE;
    }

    const char* p = json;

    if (!skip_to_key(&p, "applications")) {
        free(json);
        return FALSE;
    }

    if (!find_char(&p, '[')) {
        free(json);
        return FALSE;
    }

    hashtable_lock(ht);

    while (*p) {
        skip_whitespace(&p);
        if (*p == ']') break;
        if (*p == ',') { p++; continue; }

        if (!find_char(&p, '{')) break;

        char exe_path[MAX_PATH] = {0};
        ULONGLONG total_ms = 0;

        while (*p && *p != '}') {
            skip_whitespace(&p);
            if (*p == ',') { p++; continue; }
            if (*p != '"') break;

            char key[64] = {0};
            if (!parse_string(&p, key, sizeof(key))) break;

            if (!find_char(&p, ':')) break;

            if (strcmp(key, "exe_path") == 0) {
                parse_string(&p, exe_path, sizeof(exe_path));
            } else if (strcmp(key, "total_active_ms") == 0) {
                parse_number(&p, &total_ms);
            } else {
                while (*p && *p != ',' && *p != '}') p++;
            }
        }

        if (*p == '}') p++;

        if (exe_path[0]) {
            AppUsage* entry = hashtable_get_or_create(ht, exe_path);
            if (entry) {
                entry->total_active_ms = total_ms;
                entry->last_seen_timestamp = get_wall_clock_ms();
            }
        }
    }

    hashtable_unlock(ht);
    free(json);
    return TRUE;
}
