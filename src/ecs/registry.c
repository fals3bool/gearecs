#include <ecs/registry.h>

#include "mem/list.h"
#include "mem/map.h"
#include <mem/array.h>

// vi :170

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MaxEntities 65355

typedef struct {
  char *name;
  Signature mask;
} Layer;

struct Archetype {
  Signature signature;
  List **components;
  List *entities;
};

struct Registry {
  EntityData *entities; // EntityData - GameObjects
  Entity entity_count;
  Entity entity_alloc;

  Entity *free_entities; // Free entities stack
  Entity free_count;
  Entity free_alloc;

  struct {
    Map *byName;
    List *byId;
  } components;

  Map *archetypes;
  List *systems[EcsTotalPhases];

  Layer *layers; // Layer stack (order + collision)
  EcsID layer_count;
  EcsID layer_alloc;
};

// ###### //
//  UTIL  //
// ###### //

void EcsLogStatus(ECS *ecs) {
  printf(" ¬-¬-¬- ECS STATUS ¬-¬-¬- \n\n");
  // Entities
  printf(" ¬-¬- ENTITIES ¬-¬- \n");
  printf("[ENTITY] Alive: %u (alloc: %u)\n", ecs->entity_count, ecs->entity_alloc);
  printf("[ENTITY] Free: %u (alloc: %u)\n", ecs->free_count, ecs->free_alloc);
  printf("\n");
  // Components
  printf(" ¬-¬- COMPONENTS ¬-¬- \n");
  for (uint16_t i = 0; i < ListCount(ecs->components.byId); i++) {
    Component *c = ListGet(ecs->components.byId, i);
    printf("[COMPONENT] Size: %2zu | Name: %s\n", c->size, c->name);
    if (c->dtor)
      printf("          - dtor: %p\n", (void *)c->dtor);
  }
  printf("\n");
  // Systems
  printf(" ¬-¬- SYSTEMS ¬-¬- \n");
  for (int i = 0; i < EcsTotalPhases; i++) {
    for (int si = 0; si < ListCount(ecs->systems[i]); si++) {
      System *s = ListGet(ecs->systems[i], si);
      printf("[SYSTEM] signature: %lb\n", s->mask);
    }
  }
  printf("\n");
  // Layers
  printf(" ¬-¬- LAYERS ¬-¬- \n");
  printf("[LAYER] Count: %u | Alloc: %u\n", ecs->layer_count, ecs->layer_alloc);
  for (EcsID i = 0; i < ecs->layer_count; i++) {
    printf("[LAYER] Name: %s | Mask: %lb\n", ecs->layers[i].name, ecs->layers[i].mask);
  }
  printf("\n");
}

// ############# //
//  INIT & FREE  //
// ############# //

static void EcsInitEntities(ECS *ecs) {
  ecs->entities = NULL;
  ecs->entity_count = 0;
  ecs->entity_alloc = 0;
  ecs->free_entities = NULL;
  ecs->free_count = 0;
  ecs->free_alloc = 0;
  ecs->layers = NULL;
  ecs->layer_count = 0;
  ecs->layer_alloc = 0;
}

static void EcsFreeEntities(ECS *ecs) {
  free(ecs->entities);
  ecs->entities = NULL;
  ecs->entity_count = 0;
  ecs->entity_alloc = 0;
  free(ecs->free_entities);
  ecs->free_entities = NULL;
  ecs->free_count = 0;
  ecs->free_alloc = 0;
  if (ecs->layers) {
    free(ecs->layers);
    ecs->layers = NULL;
    ecs->layer_count = 0;
    ecs->layer_alloc = 0;
  }
}

static void EcsInitComponents(ECS *ecs) {
  ecs->components.byName = MapInit(StringHash, StringEquals);
  ecs->components.byId = ListInit(sizeof(Component));
}

static void EcsFreeComponents(ECS *ecs) {
  MapFree(ecs->components.byName);
  ListFree(ecs->components.byId);
}

static uint64_t SignatureHash(const void *key) { return *(Signature *)key; }
static bool SignatureEquals(const void *a, const void *b) {
  return *(Signature *)a - *(Signature *)b == 0;
}

static void EcsInitArchetypes(ECS *ecs) {
  ecs->archetypes = MapInit(SignatureHash, SignatureEquals);
}

static void EcsFreeArchetypes(ECS *ecs) { MapFree(ecs->archetypes); }

static void EcsInitSystems(ECS *ecs) {
  for (int i = 0; i < EcsTotalPhases; i++)
    ecs->systems[i] = ListInit(sizeof(System));
}

void EcsFreeSystems(ECS *ecs) {
  for (int i = 0; i < EcsTotalPhases; i++)
    ListFree(ecs->systems[i]);
}

// ########## //
//  REGISTRY  //
// ########## //

ECS *EcsRegistry(void) {
  ECS *ecs = malloc(sizeof(ECS));
  EcsInitEntities(ecs);
  EcsInitComponents(ecs);
  EcsInitArchetypes(ecs);
  EcsInitSystems(ecs);
  return ecs;
}

void EcsFree(ECS *ecs) {
  EcsFreeSystems(ecs);
  EcsFreeArchetypes(ecs);
  EcsFreeComponents(ecs);
  EcsFreeEntities(ecs);
  free(ecs);
  // printf("GEARECS: Registry freed successfully!\n");
}

// ######## //
//  ENTITY  //
// ######## //

Archetype *EcsGetOrCreateArchetype(ECS *ecs, Signature signature) {
  Archetype *src = MapGet(ecs->archetypes, &signature);
  if (src != NULL)
    return src;

  uint16_t ncomp = __builtin_popcountll(signature);
  src = malloc(sizeof(Archetype));
  src->signature = signature;
  src->components = calloc(ncomp, sizeof(List *));
  Signature s = signature;
  while (s) {
    uint16_t id = __builtin_ctzll(s);
    s &= s - 1;
    uint16_t index = __builtin_popcountll(signature & ((1ULL << id) - 1ULL));
    Component *c = ListGet(ecs->components.byId, id);
    src->components[index] = ListInit(c->size);
  }
  src->entities = ListInit(sizeof(Entity));

  MapPut(ecs->archetypes, &src->signature, src);
  return src;
}

Entity EcsEntity(ECS *ecs, char *tag) {
  Entity e;
  if (ecs->free_count > 0) {
    e = ecs->free_entities[--ecs->free_count];
  } else {
    if (ecs->entity_count >= MaxEntities)
      return InvalidID;
    e = ecs->entity_count++;
  }
  assert(e < MaxEntities && "Exceeded maximum number of entities");
  Archetype *src = EcsGetOrCreateArchetype(ecs, 0);
  EntityData ed = {tag, true, true, 0, {src, ListCount(src->entities)}};
  ListPush(src->entities, &e);
  Entity alloc =
      MemPushBack((void **)&ecs->entities, ecs->entity_alloc, e, &ed, sizeof(EntityData));
  // if (alloc == 0) // this should never happend
  //   return InvalidID;
  ecs->entity_alloc = alloc;
  return e;
}

bool EcsEntityIsAlive(ECS *ecs, Entity e) {
  for (Entity i = 0; i < ecs->free_count; i++)
    if (ecs->free_entities[i] == e)
      return false;
  return true;
}

void EcsEntityFree(ECS *ecs, Entity e) {
  Archetype *src = ecs->entities[e].location.archetype;
  uint16_t index = ecs->entities[e].location.index;
  Signature s = src->signature;
  while (s) {
    uint16_t id = __builtin_ctzll(s);
    s &= s - 1;
    uint16_t srcc = __builtin_popcountll(src->signature & ((1ULL << id) - 1ULL));
    Component *c = ListGet(ecs->components.byId, id);
    void *data = ListGet(src->components[srcc], index);
    if (c->dtor)
      c->dtor(data);
    ListPop(src->components[srcc], index);
  }
  ListPop(src->entities, index);
  if (index < ListCount(src->entities)) {
    Entity moved = *(Entity *)ListGet(src->entities, index);
    EntityData *med = &ecs->entities[moved];
    med->location.index = index;
  }
  ecs->entities[e] = (EntityData){0};

  // if (ecs->free_count < MaxEntities) {
  Entity alloc = MemPushBack((void **)&ecs->free_entities, ecs->free_alloc,
                             ecs->free_count, &e, sizeof(Entity));
  ecs->free_alloc = alloc;
  ecs->free_count++;
  // }
}

Entity EcsEntityCount(ECS *ecs) { return ecs->entity_count - ecs->free_count; }

void EcsForEachEntity(ECS *ecs, Script script) {
  for (Entity e = 0; e < ecs->entity_count; e++) {
    if (!EcsEntityIsAlive(ecs, e))
      continue;
    script(ecs, e);
  }
}

// ######### //
//   STATE   //
// ######### //

EntityData *EcsEntityData(ECS *ecs, Entity e) {
  assert(e < MaxEntities && "Invalid entity");
  assert(e < ecs->entity_count && "Entity does not exist");
  return &ecs->entities[e];
}

Entity EntityFindByTag(ECS *ecs, char *tag) {
  for (Entity e = 0; e < ecs->entity_count; e++) {
    if (strcmp(ecs->entities[e].tag, tag) == 0)
      return e;
  }
  return InvalidID;
}

bool EntityHasTag(ECS *ecs, Entity e, char *tag) {
  assert(e < MaxEntities && "Invalid entity");
  assert(e < ecs->entity_count && "Entity does not exist");
  return strcmp(ecs->entities[e].tag, tag) == 0;
}

void EntitySetActiveSelf(ECS *ecs, Entity e, bool active) {
  assert(e < MaxEntities && "Invalid entity");
  assert(e < ecs->entity_count && "Entity does not exist");
  ecs->entities[e].active = active;
}

bool EntityIsActive(ECS *ecs, Entity e) {
  assert(e < MaxEntities && "Invalid entity");
  assert(e < ecs->entity_count && "Entity does not exist");
  return ecs->entities[e].active;
}

void EntitySetVisibleSelf(ECS *ecs, Entity e, bool visible) {
  assert(e < MaxEntities && "Invalid entity");
  assert(e < ecs->entity_count && "Entity does not exist");
  ecs->entities[e].visible = visible;
}

bool EntityIsVisible(ECS *ecs, Entity e) {
  assert(e < MaxEntities && "Invalid entity");
  assert(e < ecs->entity_count && "Entity does not exist");
  return ecs->entities[e].visible;
}

// ########### //
//  COMPONENT  //
// ########### //

Component *EcsComponent(ECS *ecs, char *name, size_t size, void (*dtor)(void *)) {
  // maximum number of components for signatures
  if (MapCount(ecs->components.byName) >= 64)
    return NULL;

  Component tmp = {ListCount(ecs->components.byId), name, size, dtor};
  ListPush(ecs->components.byId, &tmp);

  MapPut(ecs->components.byName, name, (void *)(uintptr_t)(tmp.id + 1));
  return ListGet(ecs->components.byId, tmp.id);
}

Component *EcsFindComponent(ECS *ecs, char *name) {
  void *v = MapGet(ecs->components.byName, name);
  if (v == NULL)
    return NULL;
  uint16_t id = (uint16_t)((uintptr_t)v - 1);
  return ListGet(ecs->components.byId, id);
}

static void EcsMoveEntity(ECS *ecs, Entity e, Archetype *dest, Component *nc,
                          void *data) {
  EntityData *ed = &ecs->entities[e];
  Archetype *src = ed->location.archetype;
  uint16_t srci = ed->location.index;

  Signature s = src->signature & dest->signature;
  while (s) {
    uint16_t id = __builtin_ctzll(s);
    s &= s - 1;
    uint16_t srcc = __builtin_popcountll(src->signature & ((1ULL << id) - 1ULL));
    uint16_t destc = __builtin_popcountll(dest->signature & ((1ULL << id) - 1ULL));
    void *cdata = ListGet(src->components[srcc], srci);
    ListPush(dest->components[destc], cdata);
    ListPop(src->components[srcc], srci);
  }

  if (nc != NULL) {
    uint16_t destc = __builtin_popcountll(dest->signature & ((1ULL << nc->id) - 1ULL));
    ListPush(dest->components[destc], data);
  }

  ListPop(src->entities, srci);
  ListPush(dest->entities, &e);
  ed->location.archetype = dest;
  ed->location.index = ListCount(dest->entities) - 1;

  if (srci < ListCount(src->entities)) {
    Entity moved = *(Entity *)ListGet(src->entities, srci);
    EntityData *med = &ecs->entities[moved];
    med->location.index = srci;
  }
}

void EcsAddComponent(ECS *ecs, Entity e, char *name, void *data) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Component *c = EcsFindComponent(ecs, name);
  assert(c != NULL && "Component does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  assert((src->signature & (1ULL << c->id)) == 0 && "Entity already has this component");

  Signature sig = src->signature | (1ULL << c->id);
  Archetype *dest = EcsGetOrCreateArchetype(ecs, sig);
  EcsMoveEntity(ecs, e, dest, c, data);
}

void EcsRemoveComponent(ECS *ecs, Entity e, char *name) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Component *c = EcsFindComponent(ecs, name);
  assert(c != NULL && "Component does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  assert((src->signature & (1ULL << c->id)) != 0 &&
         "Entity does not have this component");

  Signature sig = src->signature & ~(1ULL << c->id);
  Archetype *dest = EcsGetOrCreateArchetype(ecs, sig);
  EcsMoveEntity(ecs, e, dest, NULL, NULL);
}

void *EcsGetComponent(ECS *ecs, Entity e, char *name) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Component *c = EcsFindComponent(ecs, name);
  assert(c != NULL && "Component does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  uint16_t index = ecs->entities[e].location.index;
  // printf("Entity: %d, Component: %s\n", e, name);
  assert((src->signature & (1ULL << c->id)) && "Entity does not have this component");

  uint16_t ci = __builtin_popcountll(src->signature & ((1ULL << c->id) - 1ULL));
  return ListGet(src->components[ci], index);
}

void *EcsGetComponentOrDefault(ECS *ecs, Entity e, char *name, void *data) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Component *c = EcsFindComponent(ecs, name);
  assert(c != NULL && "Component does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  uint16_t index = ecs->entities[e].location.index;
  if ((src->signature & (1ULL << c->id)) == 0) {
    Signature sig = src->signature | (1ULL << c->id);
    Archetype *dest = EcsGetOrCreateArchetype(ecs, sig);
    EcsMoveEntity(ecs, e, dest, c, data);
    src = ecs->entities[e].location.archetype;
    index = ecs->entities[e].location.index;
  }

  uint16_t ci = __builtin_popcountll(src->signature & ((1ULL << c->id) - 1ULL));
  return ListGet(src->components[ci], index);
}

void *EcsGetComponentOrNull(ECS *ecs, Entity e, char *name) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Component *c = EcsFindComponent(ecs, name);
  assert(c != NULL && "Component does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  uint16_t index = ecs->entities[e].location.index;
  if ((src->signature & (1ULL << c->id)) == 0)
    return NULL;

  uint16_t ci = __builtin_popcountll(src->signature & ((1ULL << c->id) - 1ULL));
  return ListGet(src->components[ci], index);
}

bool EcsHasComponent(ECS *ecs, Entity e, char *name) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Component *c = EcsFindComponent(ecs, name);
  assert(c != NULL && "Component does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  Signature mask = (1ULL << c->id);
  return (src->signature & mask) == mask;
}

bool EcsHasComponents(ECS *ecs, Entity e, Signature mask) {
  assert(e < ecs->entity_count && "Entity does not exist");

  Archetype *src = ecs->entities[e].location.archetype;
  return (src->signature & mask) == mask;
}

// ########### //
//  SIGNATURE  //
// ########### //

Signature EcsSignatureImpl(ECS *ecs, const char *str) {
  char buffer[256];
  strncpy(buffer, str, sizeof(buffer) - 1);
  buffer[sizeof(buffer) - 1] = '\0';

  Signature mask = 0;
  char *tok = strtok(buffer, ",");
  while (tok != NULL) {
    while (isspace((unsigned char)*tok))
      tok++;
    char *end = tok + strlen(tok) - 1;
    while (end > tok && isspace((unsigned char)*end))
      *end-- = '\0';

    Component *c = EcsFindComponent(ecs, tok);
    assert(c != NULL && "Component not found");
    mask |= 1ULL << c->id;

    tok = strtok(NULL, ",");
  }
  return mask;
}

// ######### //
//  SYSTEMS  //
// ######### //

void EcsAddSystem(ECS *ecs, Script s, EcsPhase phase, Signature mask) {
  if (phase >= EcsTotalPhases)
    return;

  System sys = {s, mask};
  ListPush(ecs->systems[phase], &sys);
}

void EcsRunSystems(ECS *ecs, EcsPhase phase) {
  for (int i = 0; i < ListCount(ecs->systems[phase]); i++) {
    System *s = ListGet(ecs->systems[phase], i);
    for (Entity e = 0; e < ecs->entity_count; e++) {
      if (EntityIsActive(ecs, e) && EcsHasComponents(ecs, e, s->mask))
        s->run(ecs, e);
    }
  }
}

// ######## //
//  LAYERS  //
// ######## //

uint8_t LayerIndex(ECS *ecs, char *name) {
  for (int i = 0; i < ecs->layer_count; i++)
    if (strcmp(ecs->layers[i].name, name) == 0)
      return i;
  assert(!"Layer does not exist!");
  return ecs->layer_count;
}

void AddLayer(ECS *ecs, char *name) {
  EcsID count = ecs->layer_count;
  EcsID alloc = ecs->layer_alloc;

  Layer ly = {name, (Signature)-1}; // all enabled
  MemPushBack((void **)&ecs->layers, alloc, count, &ly, sizeof(Layer));

  ecs->layer_count++;
  ecs->layer_alloc = alloc;
}

void EcsFreeLayers(ECS *ecs) {
  if (ecs->layers)
    free(ecs->layers);
  ecs->layers = NULL;
  ecs->layer_count = 0;
}

void EntitySetLayer(ECS *ecs, Entity e, char *layer) {
  uint8_t ly = LayerIndex(ecs, layer);
  ecs->entities[e].layer = ly;
}

void LayerEnable(ECS *ecs, char *layer1, char *layer2) {
  uint8_t ly1 = LayerIndex(ecs, layer1);
  uint8_t ly2 = LayerIndex(ecs, layer2);
  ecs->layers[ly1].mask |= (1ULL << ly2);
  ecs->layers[ly2].mask |= (1ULL << ly1);
}

void LayerDisable(ECS *ecs, char *layer1, char *layer2) {
  uint8_t ly1 = LayerIndex(ecs, layer1);
  uint8_t ly2 = LayerIndex(ecs, layer2);
  ecs->layers[ly1].mask &= ~(1ULL << ly2);
  ecs->layers[ly2].mask &= ~(1ULL << ly1);
}

void LayerDisableAll(ECS *ecs, char *layer) {
  uint8_t ly = LayerIndex(ecs, layer);
  for (uint8_t l = 0; l < ecs->layer_count; l++)
    ecs->layers[l].mask &= ~(1ULL << ly);
  ecs->layers[ly].mask = 0;
}

bool LayerIncludes(ECS *ecs, uint8_t layer1, uint8_t layer2) {
  if (ecs->layer_count == 0)
    return true;
  Signature mask = (1ULL << layer2);
  return (ecs->layers[layer1].mask & mask) == mask;
}
