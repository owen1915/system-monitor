#ifndef STORAGE_H
#define STORAGE_H

#include "config.h"
#include "hash_table.h"

BOOL storage_load(HashTable* ht, const char* filepath);
BOOL storage_save(HashTable* ht, const char* filepath);
char* storage_to_json(HashTable* ht);

#endif
