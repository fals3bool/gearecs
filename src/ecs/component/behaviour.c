#include <ecs/component.h>

void AddScript(ECS *ecs, Entity e, Script s, EcsPhase phase) {
  Behaviour *beh = GetComponentOrDefault(ecs, e, Behaviour, {0});
  beh->scripts[phase] = s;
}
