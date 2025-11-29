#include "entity.hpp"
#include "item.hpp"
#include "raymath.h"
#include <cstdio>

// EntityManager methods
void EntityManager::clear() {
    for (auto& ent : entities) {
        if (ent.texture.id != 0) {
            UnloadTexture(ent.texture);
        }
    }
    entities.clear();
}

void EntityManager::create_entity(Entity ent) {
    ent.set_position(ent.position);
    ent.direction = static_cast<Direction>(GetRandomValue(0, 7));
    ent.cur_move_anim_extra_frame = MOVE_ANIMATION_EXTRA_FRAMES;
    entities.push_back(ent);
    printf("Created entity at index %zu. Instance counter is now %zu\n", 
           entities.size() - 1, entities.size());
}

void EntityManager::remove_entity(int index) {
    if (index < 0 || index >= static_cast<int>(entities.size())) {
        printf("Warning: Tried to delete entity with invalid index %i, instance counter: %zu\n", 
               index, entities.size());
        return;
    }

    entities.erase(entities.begin() + index);
    printf("Deleted entity index %i, %zu instances left on map.\n", 
           index, entities.size());
}

bool EntityManager::any_entity_exists_on_tile(int col, int row, Entity* ignore, 
                                               int* out_index) const {
    Vector2 pos = {static_cast<float>(col), static_cast<float>(row)};
    
    for (size_t i = 0; i < entities.size(); i++) {
        const Entity* ent = &entities[i];
        if (ignore && ent == ignore) continue;

        Vector2 ent_target_position = ent->get_tile_infront();
        if ((ent->state == EntityState::MOVE && Vector2Equals(ent_target_position, pos)) ||
            (ent->state != EntityState::MOVE && Vector2Equals(ent->original_position, pos)) ||
            (ent->is_swapping && Vector2Equals(ent->original_position, pos))) {
            if (out_index) *out_index = static_cast<int>(i);
            return true;
        }
    }
    return false;
}

void EntityManager::decrement_notif_timers() {
    for (auto& popup : damage_popups) {
        popup.update();
    }
}

// Legacy compatibility functions (thin wrappers for old code)
void set_entity_position(Entity* ent, Vector2 pos) {
    ent->set_position(pos);
}

Vector2 get_tile_infront_entity(const Entity* ent) {
    return ent->get_tile_infront();
}

Vector2 get_active_position(Entity* ent) {
    return ent->get_active_position();
}

bool entity_reached_destination(Entity* ent) {
    return ent->reached_destination();
}

void reset_entity_state(Entity* ent, bool use_turn) {
    ent->reset_state(use_turn);
}

void move_entity_forward(Entity* ent) {
    ent->move_forward();
}

void increment_entity_fade(Entity* ent) {
    ent->increment_fade();
}

bool is_entity_dead(const Entity* ent) {
    return ent->is_dead();
}

bool entity_finished_turn(const Entity* ent) {
    return ent->finished_turn();
}

bool sync_moving_entity_exists(const EntityManager* entity_mgr) {
    for (const auto& ent : entity_mgr->entities) {
        if (ent.sync_move) return true;
    }
    return false;
}

Vector2 find_random_empty_floor_tile(const MapData* map_data, 
                                      const ItemManager* item_mgr,
                                      const EntityManager* entity_mgr) {
    while (true) {
        int col = GetRandomValue(0, MAX_COLS - 1);
        int row = GetRandomValue(0, MAX_ROWS - 1);

        if (map_data->tiles[col + 1][row].type == TILE_CORRIDOR) continue;
        if (map_data->tiles[col][row + 1].type == TILE_CORRIDOR) continue;
        if (map_data->tiles[col - 1][row].type == TILE_CORRIDOR) continue;
        if (map_data->tiles[col][row - 1].type == TILE_CORRIDOR) continue;

        if (map_data->tiles[col][row].type != TILE_FLOOR) continue;
        if (item_mgr->item_exists_on_tile(col, row)) continue;
        if (entity_mgr->any_entity_exists_on_tile(col, row, nullptr)) continue;

        return {static_cast<float>(col), static_cast<float>(row)};
    }
}
