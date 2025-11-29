#pragma once

#include "types.hpp"
#include "dungeon.h"
#include <vector>

class ItemManager {
public:
    std::vector<Item> items;

    void clear();
    void create_item(Item item);
    void delete_item(int index);
    bool item_exists_on_tile(int col, int row, int* out_index = nullptr) const;
    void spawn_items_on_random_tiles(Item item, const MapData* map_data, int min, int max);
    const char* get_item_name(ItemType type) const;
};

// Entity inventory functions
void delete_item_from_inventory(Entity* entity, int index);
void drop_item(Entity* entity, int index, ItemManager* item_mgr);
void pickup_item(Entity* entity, int index, ItemManager* item_mgr);
void drop_random_item(Entity* entity, ItemManager* item_mgr);
void scan_items_for_pickup(Entity* entity, ItemManager* item_mgr);

