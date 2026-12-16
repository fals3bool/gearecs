#include <ecs/registry.h>

#include <stdio.h>

#define PRINT_ID(world, entity)                                                          \
  printf("{id:%d, tag:%s}\n", entity, EcsEntityData(world, entity)->tag)

typedef struct {
  float x;
  float y;
} Position;

typedef struct {
  float x;
  float y;
} Velocity;

typedef struct {
  float x;
  float y;
} Acceleration;

typedef struct {
  float width;
  float height;
} Size;

typedef struct {
  float angle;
} Rotation;

typedef struct {
  float r;
  float g;
  float b;
  float a;
} Color;

typedef struct {
  float current;
  float max;
} Health;

typedef struct {
  float value;
} Damage;

typedef struct {
  float speed;
} Movement;

typedef struct {
  unsigned int value;
} Score;

typedef struct {
  unsigned int id;
} PlayerID;

typedef struct {
  char name[32];
} Name;

typedef struct {
  bool visible;
} Visibility;

typedef struct {
  bool enabled;
} Enabled;

typedef struct {
  int layer;
  int order;
} RenderOrder;

typedef struct {
  float x;
  float y;
  float width;
  float height;
} Rectangle;

typedef struct {
  float radius;
} Circle;

typedef struct {
  float mass;
  float friction;
  float restitution;
} PhysicsMaterial;

void Move(ECS *ecs, Entity e) {
  Position *pos = GetComponent(ecs, e, Position);
  pos->x += 100;
  printf("\nFrom system [MOVE] -> x += 100\n");
}

void Print(ECS *ecs, Entity e) {
  Position *pos = GetComponent(ecs, e, Position);
  printf("\nFrom system [PRINT] -> position: {%.2f, %.2f}\n", pos->x, pos->y);
}

int main(void) {

  // ECS REGISTRY

  ECS *world = EcsRegistry();

  // ENTITIES

  Entity e0 = EcsEntity(world, "e0");
  Entity e1 = EcsEntity(world, "e1");
  Entity e2 = EcsEntity(world, "e2");
  Entity e3 = EcsEntity(world, "e3");
  Entity e4 = EcsEntity(world, "e4");

  EcsEntityFree(world, e1);
  EcsEntityFree(world, e3);

  Entity e5 = EcsEntity(world, "e5");
  Entity e6 = EcsEntity(world, "e6");

  EcsEntityFree(world, e0);
  EcsEntityFree(world, e4);
  EcsEntityFree(world, e2);

  Entity e7 = EcsEntity(world, "e7");
  Entity e8 = EcsEntity(world, "e8");
  Entity e9 = EcsEntity(world, "e9");

  e0 = EcsEntity(world, "e0");
  e1 = EcsEntity(world, "e1");
  e2 = EcsEntity(world, "e2");
  e3 = EcsEntity(world, "e3");
  e4 = EcsEntity(world, "e4");

  PRINT_ID(world, e0);
  PRINT_ID(world, e1);
  PRINT_ID(world, e2);
  PRINT_ID(world, e3);
  PRINT_ID(world, e4);
  PRINT_ID(world, e5);
  PRINT_ID(world, e6);
  PRINT_ID(world, e7);
  PRINT_ID(world, e8);
  PRINT_ID(world, e9);

  // COMPONENTS

  Component(world, Position);
  Component(world, Velocity);
  Component(world, Acceleration);
  Component(world, Size);
  Component(world, Rotation);
  Component(world, Color);
  Component(world, Health);
  Component(world, Damage);
  Component(world, Movement);
  Component(world, Score);
  Component(world, PlayerID);
  Component(world, Name);
  Component(world, Visibility);
  Component(world, Enabled);
  Component(world, RenderOrder);
  Component(world, Rectangle);
  Component(world, Circle);
  Component(world, PhysicsMaterial);

  // ARCHETYPES

  AddComponent(world, e0, Position, {23, 25});
  AddComponent(world, e0, Velocity, {1, 2});
  AddComponent(world, e0, Acceleration, {0, 1});

  AddComponent(world, e1, Position, {10, 20});
  AddComponent(world, e1, Velocity, {5, 5});

  AddComponent(world, e2, Position, {0, 0});

  AddComponent(world, e3, Health, {100, 100});
  AddComponent(world, e3, Damage, {10});
  AddComponent(world, e3, Movement, {5});

  AddComponent(world, e4, Position, {50, 50});
  AddComponent(world, e4, Size, {32, 32});
  AddComponent(world, e4, Rotation, {90});
  AddComponent(world, e4, Color, {1, 0, 0, 1});

  AddComponent(world, e5, Name, {"Player"});
  AddComponent(world, e5, PlayerID, {1});
  AddComponent(world, e5, Score, {1000});
  AddComponent(world, e5, Visibility, {true});
  AddComponent(world, e5, Enabled, {true});

  RemoveComponent(world, e0, Velocity);
  RemoveComponent(world, e0, Acceleration);

  RemoveComponent(world, e1, Position);

  RemoveComponent(world, e3, Health);
  RemoveComponent(world, e3, Damage);

  RemoveComponent(world, e4, Size);
  RemoveComponent(world, e4, Color);

  AddComponent(world, e0, Rotation, {45});
  AddComponent(world, e0, Size, {64, 64});

  AddComponent(world, e1, Acceleration, {2, 3});
  AddComponent(world, e1, Health, {50, 100});

  AddComponent(world, e2, Velocity, {10, 10});
  AddComponent(world, e2, Health, {75, 100});
  AddComponent(world, e2, Damage, {20});

  AddComponent(world, e3, Position, {100, 100});
  AddComponent(world, e3, Velocity, {3, 3});

  AddComponent(world, e4, Color, {0, 1, 0, 1});
  AddComponent(world, e4, PhysicsMaterial, {10, 0.5, 0.8});

  AddComponent(world, e5, Position, {200, 200});
  AddComponent(world, e5, Rectangle, {0, 0, 100, 100});

  // SYSTEMS

  System(world, Move, 0, Position);
  System(world, Print, 1, Position);

  // RUN SYSTEMS UNDER EXECUTION LAYERS
  EcsRunSystems(world, 1);
  EcsRunSystems(world, 0);
  EcsRunSystems(world, 1);

  EcsLogStatus(world);

  EcsFree(world);

  return 0;
}
