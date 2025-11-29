#pragma once

#include "types.hpp"
#include "entity.hpp"
#include "item.hpp"
#include "dungeon.h"

Vector2 position_to_grid_position(Vector2 pos);
void render_entity(Entity* ent, Font* fonts, EntityManager* entity_mgr);
void render_ui(GameStateInfo* gsi, Entity* player, Font* fonts, ItemManager* item_mgr);
void render_items(ItemManager* item_mgr, Entity* player, MapData* map_data,
                  Texture2D tex_spilledcup, Texture2D tex_stick, Texture2D tex_apple);
void render_fog(Entity* player, MapData* map_data, RenderTexture2D* fog_texture, 
                Camera2D* camera, int window_width, int window_height);

