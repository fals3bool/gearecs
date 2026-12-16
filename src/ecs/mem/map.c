#include "map.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const void *key;
  void *value;
} HashEntry;

struct Map {
  HashEntry *entries;
  uint16_t alloc;
  uint16_t count;
  HashFn hash;
  HashEqualsFn equals;
};

Map *MapInit(HashFn hash, HashEqualsFn equals) {
  if (!hash || !equals)
    return NULL;

  Map *table = malloc(sizeof(Map));
  if (!table)
    return NULL;

  table->alloc = 16;
  table->count = 0;
  table->entries = calloc(table->alloc, sizeof(HashEntry));
  if (!table->entries) {
    free(table);
    return NULL;
  }

  table->equals = equals;
  table->hash = hash;
  return table;
}

void MapFree(Map *table) {
  if (!table)
    return;
  free(table->entries);
  free(table);
}

static bool MapExpand(Map *table) {
  uint16_t nalloc = table->alloc * 2;
  if (nalloc < table->alloc)
    return false;

  HashEntry *nentries = calloc(nalloc, sizeof(HashEntry));
  if (nentries == NULL)
    return false;

  for (uint16_t i = 0; i < table->alloc; i++) {
    HashEntry e = table->entries[i];
    if (e.key != NULL) {
      uint64_t hash = table->hash(e.key);
      uint16_t index = (size_t)(hash & (uint64_t)(nalloc - 1));
      while (nentries[index].key != NULL) {
        index++;
        if (index >= nalloc)
          index = 0;
      }
      nentries[index].key = e.key;
      nentries[index].value = e.value;
    }
  }

  free(table->entries);
  table->entries = nentries;
  table->alloc = nalloc;
  return true;
}

static uint16_t MapIndex(Map *table, const void *key) {
  uint64_t hash = table->hash(key);
  size_t index = (size_t)(hash & (uint64_t)(table->alloc - 1));
  while (table->entries[index].key != NULL) {
    if (table->equals(table->entries[index].key, key))
      break;
    index++;
    if (index >= table->alloc)
      index = 0;
  }
  return index;
}

void *MapPut(Map *table, const void *key, void *value) {
  assert(key != NULL);
  assert(value != NULL);

  if (table->count >= table->alloc * 3 / 4) {
    if (!MapExpand(table))
      return NULL;
  }

  uint16_t index = MapIndex(table, key);
  if (table->entries[index].key == NULL)
    table->count++;
  table->entries[index].key = key;
  table->entries[index].value = value;
  return table->entries[index].value;
}

void *MapGet(Map *table, const void *key) {
  assert(key != NULL);

  uint16_t index = MapIndex(table, key);
  return table->entries[index].key ? table->entries[index].value : NULL;
}

uint16_t MapCount(Map *table) { return table->count; }

uint64_t StringHash(const void *key) {
  const unsigned char *bytes = key;
  uint64_t hash = 14695981039346656037ULL; /* FNV-1a 64-bit offset basis */
  while (*bytes) {
    hash ^= (uint64_t)*bytes++;
    hash *= 1099511628211ULL; /* FNV-1a 64-bit prime */
  }
  return hash;
}

bool StringEquals(const void *a, const void *b) {
  return strcmp((const char *)a, (const char *)b) == 0;
}
