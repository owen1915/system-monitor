#include "hash_table.h"
#include <stdlib.h>
#include <string.h>

static unsigned long hash_string(const char* str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

static unsigned int get_bucket_index(const char* key) {
    return hash_string(key) % HASH_TABLE_SIZE;
}

void hashtable_init(HashTable* ht) {
    memset(ht->buckets, 0, sizeof(ht->buckets));
    ht->count = 0;
    InitializeCriticalSection(&ht->lock);
}

void hashtable_destroy(HashTable* ht) {
    hashtable_lock(ht);
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        AppUsage* entry = ht->buckets[i];
        while (entry) {
            AppUsage* next = entry->next;
            free(entry);
            entry = next;
        }
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
    hashtable_unlock(ht);
    DeleteCriticalSection(&ht->lock);
}

void hashtable_lock(HashTable* ht) {
    EnterCriticalSection(&ht->lock);
}

void hashtable_unlock(HashTable* ht) {
    LeaveCriticalSection(&ht->lock);
}

AppUsage* hashtable_find(HashTable* ht, const char* exe_path) {
    unsigned int index = get_bucket_index(exe_path);
    AppUsage* entry = ht->buckets[index];

    while (entry) {
        if (_stricmp(entry->exe_path, exe_path) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

AppUsage* hashtable_get_or_create(HashTable* ht, const char* exe_path) {
    AppUsage* entry = hashtable_find(ht, exe_path);
    if (entry) {
        return entry;
    }

    if (ht->count >= MAX_APPS) {
        return NULL;
    }

    entry = (AppUsage*)malloc(sizeof(AppUsage));
    if (!entry) {
        return NULL;
    }

    strncpy(entry->exe_path, exe_path, MAX_PATH - 1);
    entry->exe_path[MAX_PATH - 1] = '\0';
    entry->total_active_ms = 0;
    entry->last_seen_timestamp = 0;

    unsigned int index = get_bucket_index(exe_path);
    entry->next = ht->buckets[index];
    ht->buckets[index] = entry;
    ht->count++;

    return entry;
}

void hashtable_foreach(HashTable* ht, HashTableIterator callback, void* context) {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        AppUsage* entry = ht->buckets[i];
        while (entry) {
            if (!callback(entry, context)) {
                return;
            }
            entry = entry->next;
        }
    }
}

void hashtable_clear(HashTable* ht) {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        AppUsage* entry = ht->buckets[i];
        while (entry) {
            AppUsage* next = entry->next;
            free(entry);
            entry = next;
        }
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
}
