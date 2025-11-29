#pragma once

#include "types.hpp"
#include "vector_utils.hpp"
#include "dungeon.h"
#include <vector>

class EntityManager {
public:
    std::vector<Entity> entities;
    std::array<DamagePopup, MAX_DAMAGE_POPUPS> damage_popups = {};

    void clear();
    void create_entity(Entity ent);
    void remove_entity(int index);
    bool any_entity_exists_on_tile(int col, int row, Entity* ignore, int* out_index = nullptr) const;
    void decrement_notif_timers();
};

// Entity position/state functions
void set_entity_position(Entity* ent, Vector2 pos);
Vector2 get_tile_infront_entity(const Entity* ent);
Vector2 get_active_position(Entity* ent);
bool entity_reached_destination(Entity* ent);

// Entity state management
void reset_entity_state(Entity* ent, bool use_turn);
void move_entity_forward(Entity* ent);
void increment_entity_fade(Entity* ent);

// Entity queries
bool is_entity_dead(const Entity* ent);
bool entity_finished_turn(const Entity* ent);
bool sync_moving_entity_exists(const EntityManager* entity_mgr);

// Find empty tile
Vector2 find_random_empty_floor_tile(const MapData* map_data, 
                                      const class ItemManager* item_mgr,
                                      const EntityManager* entity_mgr);

