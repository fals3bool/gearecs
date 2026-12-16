#ifndef GEARECS_CORE_HASHTABLE_H
#define GEARECS_CORE_HASHTABLE_H

/**
 * @file hash_table.h
 * @brief Private generic open-addressing hash table.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint64_t (*HashFn)(const void *key);
typedef bool (*HashEqualsFn)(const void *a, const void *b);

typedef struct Map Map;

Map *MapInit(HashFn hash, HashEqualsFn equals);

void MapFree(Map *table);

void *MapPut(Map *table, const void *key, void *value);

void *MapGet(Map *table, const void *key);

uint16_t MapCount(Map *table);

// STRINGS
uint64_t StringHash(const void *key);
bool StringEquals(const void *a, const void *b);

#endif
