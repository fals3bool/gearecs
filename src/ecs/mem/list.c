#include "list.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

struct List {
  void *items;
  size_t nsize;
  uint16_t count;
  uint16_t alloc;
};

List *ListInit(size_t nsize) {
  List *list = malloc(sizeof(List));
  if (list == NULL)
    return NULL;

  list->nsize = nsize;
  list->alloc = 4;
  list->count = 0;
  list->items = malloc(list->nsize * list->alloc);
  if (list->items == NULL) {
    free(list);
    return NULL;
  }

  return list;
}

void ListFree(List *list) {
  free(list->items);
  free(list);
}

static bool ListExpand(List *list) {
  uint16_t nalloc = list->alloc * 2;
  void **items = realloc(list->items, list->nsize * nalloc);
  if (items == NULL)
    return false;
  list->alloc = nalloc;
  list->items = items;
  return true;
}

void *ListPush(List *list, void *elem) {
  assert(list != NULL);
  assert(elem != NULL);

  if (list->alloc <= list->count) {
    if (!ListExpand(list))
      return NULL;
  }

  void *dest = (uint8_t *)list->items + list->count * list->nsize;
  memcpy(dest, elem, list->nsize);
  list->count++;
  return dest;
}

void *ListGet(List *list, uint16_t index) {
  assert(list != NULL);
  if (index >= list->count)
    return NULL;
  return (uint8_t *)list->items + index * list->nsize;
}

void ListPop(List *list, uint16_t index) {
  assert(list != NULL);
  assert(index < list->count);

  list->count--;
  void *dest = (uint8_t *)list->items + index * list->nsize;
  void *moved = (uint8_t *)list->items + list->count * list->nsize;
  memcpy(dest, moved, list->nsize);
}

uint16_t ListCount(List *list) { return list->count; }
