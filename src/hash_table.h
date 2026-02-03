#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "config.h"

typedef struct AppUsage {
    char exe_path[MAX_PATH];
    ULONGLONG total_active_ms;
    ULONGLONG last_seen_timestamp;
    struct AppUsage* next;
} AppUsage;

typedef struct {
    AppUsage* buckets[HASH_TABLE_SIZE];
    int count;
    CRITICAL_SECTION lock;
} HashTable;

void hashtable_init(HashTable* ht);
void hashtable_destroy(HashTable* ht);
void hashtable_lock(HashTable* ht);
void hashtable_unlock(HashTable* ht);

AppUsage* hashtable_get_or_create(HashTable* ht, const char* exe_path);
AppUsage* hashtable_find(HashTable* ht, const char* exe_path);

typedef BOOL (*HashTableIterator)(AppUsage* entry, void* context);
void hashtable_foreach(HashTable* ht, HashTableIterator callback, void* context);

void hashtable_clear(HashTable* ht);

#endif
