#pragma once

#include "types.hpp"
#include "entity.hpp"

void lunge_entity(Entity* ent, float lunge_distance, float lunge_speed);
int get_melee_attack_damage(Entity* ent, int* self_damage, bool* crit);
void apply_damage(Entity* to, Entity* from, int amount, bool change_direction, 
                  bool crit, EntityManager* entity_mgr);
void process_attack(Entity* ent, EntityManager* entity_mgr);
void process_entity_state(Entity* ent, EntityManager* entity_mgr);

