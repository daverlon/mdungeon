#include "item.hpp"
#include "entity.hpp"
#include "raymath.h"
#include <cstdio>

void ItemManager::clear() {
    items.clear();
    printf("Cleared all items\n");
}

void ItemManager::create_item(Item item) {
    if (item.type == ItemType::NOTHING) {
        printf("Error: Tried to create ITEM_NOTHING.\n");
        return;
    }
    items.push_back(item);
    printf("Created item. Counter: %zu\n", items.size());
}

void ItemManager::delete_item(int index) {
    if (index < 0 || index >= static_cast<int>(items.size())) {
        printf("Warning: Tried to delete item index: %i, instance counter: %zu\n", 
               index, items.size());
        return;
    }
    items.erase(items.begin() + index);
    printf("Deleted item index: %i, %zu instances left on map.\n", index, items.size());
}

bool ItemManager::item_exists_on_tile(int col, int row, int* out_index) const {
    Vector2 pos = {static_cast<float>(col), static_cast<float>(row)};
    for (size_t i = 0; i < items.size(); i++) {
        if (Vector2Equals(items[i].position, pos)) {
            if (out_index) *out_index = static_cast<int>(i);
            return true;
        }
    }
    return false;
}

void ItemManager::spawn_items_on_random_tiles(Item item, const MapData* map_data, 
                                               int min, int max) {
    int n_items = GetRandomValue(min, max);
    int item_counter = 0;
    
    while (item_counter < n_items) {
        int col = GetRandomValue(0, MAX_COLS - 1);
        int row = GetRandomValue(0, MAX_ROWS - 1);

        // Check adjacent tiles for corridor
        if (map_data->tiles[col + 1][row].type == TILE_CORRIDOR) continue;
        if (map_data->tiles[col][row + 1].type == TILE_CORRIDOR) continue;
        if (map_data->tiles[col - 1][row].type == TILE_CORRIDOR) continue;
        if (map_data->tiles[col][row - 1].type == TILE_CORRIDOR) continue;

        if (map_data->tiles[col][row].type != TILE_FLOOR) continue;
        
        // Check if position already taken
        bool position_taken = false;
        for (const auto& existing_item : items) {
            if (Vector2Equals(existing_item.position, 
                            {static_cast<float>(col), static_cast<float>(row)})) {
                position_taken = true;
                break;
            }
        }
        if (position_taken) continue;
        
        printf("Creating item at %i, %i\n", col, row);
        item.position = {static_cast<float>(col), static_cast<float>(row)};
        item.hp = 100;
        create_item(item);
        item_counter++;
    }
}

const char* ItemManager::get_item_name(ItemType type) const {
    switch (type) {
        case ItemType::APPLE:       return "apple";
        case ItemType::STICK:       return "stick";
        case ItemType::SPILLEDCUP:  return "spilled cup";
        default:                    return "empty";
    }
}

// Entity inventory functions
void delete_item_from_inventory(Entity* entity, int index) {
    if (index >= entity->inventory_item_count) {
        printf("Warning: Tried to delete inventory item index: %i, item counter: %i\n", 
               index, entity->inventory_item_count);
        return;
    }

    for (int i = index; i < entity->inventory_item_count - 1; i++) {
        entity->inventory[i] = entity->inventory[i + 1];
    }
    entity->inventory_item_count--;
    printf("Deleted inventory item index: %i, %i items remaining.\n", 
           index, entity->inventory_item_count);
}

void drop_item(Entity* entity, int index, ItemManager* item_mgr) {
    // Check if item already exists at current position
    for (const auto& item : item_mgr->items) {
        if (Vector2Equals(entity->original_position, item.position)) {
            printf("Tried to drop item on top of existing item.\n");
            return;
        }
    }
    
    Item dropped = entity->inventory[index];
    dropped.position = entity->original_position;
    item_mgr->create_item(dropped);
    delete_item_from_inventory(entity, index);
}

void pickup_item(Entity* entity, int index, ItemManager* item_mgr) {
    if (entity->inventory_item_count < entity->inventory_size) {
        entity->inventory[entity->inventory_item_count] = item_mgr->items[index];
        entity->inventory_item_count++;
        item_mgr->delete_item(index);
    }
}

void drop_random_item(Entity* entity, ItemManager* item_mgr) {
    if (entity->inventory_item_count <= 0) return;
    if (entity->state == EntityState::MOVE) {
        printf("Tried to drop item while entity is moving.\n");
        return;
    }
    
    // Check if item already exists at current position
    for (const auto& item : item_mgr->items) {
        if (Vector2Equals(entity->position, item.position)) {
            printf("Tried to drop item on top of existing item.\n");
            return;
        }
    }

    int index = GetRandomValue(0, entity->inventory_item_count - 1);
    Item dropped = entity->inventory[index];
    dropped.position = entity->position;
    item_mgr->create_item(dropped);
    delete_item_from_inventory(entity, index);
}

void scan_items_for_pickup(Entity* entity, ItemManager* item_mgr) {
    if (!entity->can_pickup) return;
    
    Vector2 target = get_tile_infront_entity(entity);
    for (size_t i = 0; i < item_mgr->items.size(); i++) {
        const Item& item = item_mgr->items[i];
        if (entity->state == EntityState::MOVE && 
            Vector2Equals(item.position, target) &&
            !Vector2Equals(item.position, entity->original_position)) {
            pickup_item(entity, static_cast<int>(i), item_mgr);
            break;
        }
    }
}

