#pragma once

#include "types.hpp"
#include "entity.hpp"
#include "item.hpp"
#include "dungeon.h"
#include "turn_system.hpp"

// Player control - returns player's declared intent
EntityIntent control_player(Entity* player, Direction* out_direction, 
                             MapData* map_data, EntityManager* entity_mgr, 
                             ItemManager* item_mgr, Vector2 grid_mouse_position);

// Process turn system
void process_turn_system(TurnSystem* turn_sys, EntityManager* entity_mgr, 
                         ItemManager* item_mgr, MapData* map_data);

// Map utilities
void reset_tile_reservations(MapData* map_data);

// Dungeon setup
void generate_enchanted_groves_dungeon_texture(MapData* map_data, 
                                                RenderTexture2D* dungeon_texture);
void run_enchanted_groves_dungeon(GameStateInfo* gsi, EntityManager* entity_mgr, 
                                   ItemManager* item_mgr, MapData* map_data);
