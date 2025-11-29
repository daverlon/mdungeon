#include "game.hpp"
#include "ai.hpp"
#include "combat.hpp"
#include "entity_defs.h"
#include "vector_utils.hpp"
#include "raymath.h"
#include <cstdio>

void reset_tile_reservations(MapData* map_data) {
    for (int col = 0; col < MAX_COLS; col++) {
        for (int row = 0; row < MAX_ROWS; row++) {
            map_data->tiles[col][row].reserved = false;
        }
    }
}

// Player control - returns intent for turn system
EntityIntent control_player(Entity* player, Direction* out_direction,
                             MapData* map_data, EntityManager* entity_mgr,
                             ItemManager* item_mgr, Vector2 grid_mouse_position) {
    
    // Default to current direction
    *out_direction = player->direction;
    
    // Check for movement input
    bool should_move = false;
    Direction move_dir = player->direction;
    
    if (IsKeyDown(KEY_S)) {
        if (IsKeyDown(KEY_A)) {
            move_dir = Direction::DOWNLEFT;
        } else if (IsKeyDown(KEY_D)) {
            move_dir = Direction::DOWNRIGHT;
        } else {
            move_dir = Direction::DOWN;
        }
        should_move = true;
    } else if (IsKeyDown(KEY_W)) {
        if (IsKeyDown(KEY_A)) {
            move_dir = Direction::UPLEFT;
        } else if (IsKeyDown(KEY_D)) {
            move_dir = Direction::UPRIGHT;
        } else {
            move_dir = Direction::UP;
        }
        should_move = true;
    } else if (IsKeyDown(KEY_A)) {
        move_dir = Direction::LEFT;
        should_move = true;
    } else if (IsKeyDown(KEY_D)) {
        move_dir = Direction::RIGHT;
        should_move = true;
    }
    
    // Mouse aiming (for attacks)
    if (IsKeyDown(KEY_SPACE)) {
        Vector2 mouse_grid_pos_dir = Vector2Clamp(
            Vector2Subtract(grid_mouse_position, player->original_position),
            {-1.0f, -1.0f},
            {1.0f, 1.0f}
        );
        if (Vector2Length(GetMouseDelta()) != 0.0f && 
            Vector2Length(mouse_grid_pos_dir) != 0.0f) {
            *out_direction = vector_to_direction(mouse_grid_pos_dir);
        }
    }
    
    // Attack input
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !should_move) {
        return EntityIntent::ATTACK;
    }
    
    // Movement
    if (should_move) {
        *out_direction = move_dir;
        return EntityIntent::MOVE;
    }
    
    // Skip turn
    if (IsKeyPressed(KEY_PERIOD)) {
        return EntityIntent::SKIP;
    }
    
    return EntityIntent::NONE;
}

// Process the turn system phases
void process_turn_system(TurnSystem* turn_sys, EntityManager* entity_mgr,
                         ItemManager* item_mgr, MapData* map_data) {
    
    switch (turn_sys->current_phase) {
        case TurnPhase::DECLARATION:
            // Wait for player input
            break;
            
        case TurnPhase::MOVEMENT:
            // Execute movement animations
            if (turn_sys->has_more_movement()) {
                // Animate all moving entities
                bool all_reached = true;
                for (auto& ent : entity_mgr->entities) {
                    if (ent.state == EntityState::MOVE) {
                        ent.move_forward();
                        if (!ent.reached_destination()) {
                            all_reached = false;
                        }
                    }
                }
                
                // Once all animations complete, advance to next move turn
                if (all_reached) {
                    // Reset states
                    for (auto& ent : entity_mgr->entities) {
                        if (ent.state == EntityState::MOVE) {
                            ent.reset_state(false);
                        }
                    }
                    turn_sys->execute_movement_turn(entity_mgr, map_data);
                }
            }
            break;
            
        case TurnPhase::ACTION:
            // Execute actions sequentially
            if (turn_sys->has_more_actions()) {
                // Check if current action animation is complete
                bool action_complete = true;
                for (auto& ent : entity_mgr->entities) {
                    if (ent.state == EntityState::ATTACK_MELEE) {
                        ent.attack_delay += GetFrameTime();
                        if (ent.attack_delay < ATTACK_DELAY_DURATION * 3.0f) {
                            action_complete = false;
                        }
                    }
                }
                
                if (action_complete) {
                    // Reset action states
                    for (auto& ent : entity_mgr->entities) {
                        if (ent.state == EntityState::ATTACK_MELEE) {
                            ent.reset_state(false);
                        }
                    }
                    turn_sys->execute_next_action(entity_mgr, map_data);
                }
            }
            break;
            
        case TurnPhase::COMPLETE:
            // Round is done, ready for next
            break;
    }
}

// Dungeon texture generation
void generate_enchanted_groves_dungeon_texture(MapData* map_data, 
                                                RenderTexture2D* dungeon_texture) {
    BeginTextureMode(*dungeon_texture);
    ClearBackground(BLACK);
    
    for (int col = 0; col < map_data->cols; col++) {
        for (int row = 0; row < map_data->rows; row++) {
            Color tile_color;
            switch (map_data->tiles[col][row].type) {
                case TILE_WALL:
                    tile_color = {40, 40, 40, 255};
                    break;
                case TILE_FLOOR:
                    tile_color = {80, 120, 80, 255};
                    break;
                case TILE_CORRIDOR:
                    tile_color = {100, 100, 100, 255};
                    break;
                case TILE_ROOM_ENTRANCE:
                    tile_color = {120, 140, 100, 255};
                    break;
                default:
                    tile_color = BLACK;
            }
            
            DrawRectangle(col * TILE_SIZE, row * TILE_SIZE, 
                         TILE_SIZE, TILE_SIZE, tile_color);
        }
    }
    
    EndTextureMode();
}

// Setup dungeon
void run_enchanted_groves_dungeon(GameStateInfo* gsi, EntityManager* entity_mgr,
                                   ItemManager* item_mgr, MapData* map_data) {
    printf("=== Enchanted Groves Dungeon ===\n");
    
    // Generate map
    MapData generated = generate_map(DUNGEON_PRESET_BASIC);
    *map_data = generated;
    map_data->view_distance = 5.0f;
    
    // Create dungeon texture
    map_data->dungeon_texture = LoadRenderTexture(MAX_COLS * TILE_SIZE, MAX_ROWS * TILE_SIZE);
    generate_enchanted_groves_dungeon_texture(map_data, &map_data->dungeon_texture);
    
    // Set area name
    snprintf(gsi->area_name, sizeof(gsi->area_name), "Enchanted Groves");
    
    // Create player
    Entity player = default_ent_zor();
    Vector2 player_pos = find_random_empty_floor_tile(map_data, item_mgr, entity_mgr);
    player.set_position(player_pos);
    entity_mgr->create_entity(player);
    
    // Create enemies
    for (int i = 0; i < 3; i++) {
        Entity fly = create_fly_entity();
        Vector2 fly_pos = find_random_empty_floor_tile(map_data, item_mgr, entity_mgr);
        fly.set_position(fly_pos);
        entity_mgr->create_entity(fly);
    }
    
    // Spawn items
    Item apple = {ItemType::APPLE, ItemCategory::CONSUMABLE};
    item_mgr->spawn_items_on_random_tiles(apple, map_data, 3, 6);
    
    Item stick = {ItemType::STICK, ItemCategory::WEAPON};
    item_mgr->spawn_items_on_random_tiles(stick, map_data, 2, 4);
    
    printf("Dungeon setup complete!\n");
}
