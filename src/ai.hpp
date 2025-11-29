#pragma once

#include "types.hpp"
#include "entity.hpp"
#include "turn_system.hpp"
#include "dungeon.h"

// AI: Use pathfinding to move toward player, attack when adjacent
EntityIntent decide_enemy_action(const Entity* enemy, const Entity* player, 
                                  Direction* out_direction, MapData* map_data);
