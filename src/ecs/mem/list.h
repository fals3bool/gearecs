#ifndef GEARECS_CORE_ARRAYLIST_H
#define GEARECS_CORE_ARRAYLIST_H

/**
 * @file arraylist.h
 * @brief Private generic array list
 */

#include <stddef.h>
#include <stdint.h>

typedef struct List List;

List *ListInit(size_t nsize);

void ListFree(List *list);

void *ListPush(List *list, void *elem);

void *ListGet(List *list, uint16_t index);

void ListPop(List *list, uint16_t index);

uint16_t ListCount(List *list);

#endif
