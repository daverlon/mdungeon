/*
    Philosophy:
    Code the game. Nothing more.

    "just type the code for those entities." - Jon Blow
    https://youtu.be/4oky64qN5WI?t=415
*/

#include "types.hpp"
#include "vector_utils.hpp"
#include "entity.hpp"
#include "item.hpp"
#include "animation.hpp"
#include "combat.hpp"
#include "ai.hpp"
#include "renderer.hpp"
#include "game.hpp"
#include "turn_system.hpp"
#include "dungeon.h"
#include "raymath.h"

constexpr Color GREEN_SEMI_TRANSPARENT = {0, 255, 50, 32};

int main(void) {
    GameStateInfo gsi = {};
    gsi.window_width = 1280;
    gsi.window_height = 720;
    gsi.game_state = GameState::INTRO_DUNGEON;

    InitWindow(gsi.window_width, gsi.window_height, "mDungeon - Turn-Based");
    SetWindowState(FLAG_VSYNC_HINT);
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetTargetFPS(144);
    SetRandomSeed(100);

    Font fonts[1] = {
        LoadFontEx("res/fonts/YanoneKaffeesatz-Regular.ttf", 144, NULL, 0)
    };
    SetTextureFilter(fonts[0].texture, TEXTURE_FILTER_POINT);

    Camera2D camera = {0};
    camera.offset = {gsi.window_width / 2.0f, gsi.window_height / 2.0f};
    camera.target = {0.0f, 0.0f};
    camera.rotation = 0.0f;
    camera.zoom = 1.3f;

    EntityManager entity_mgr;
    ItemManager item_mgr;
    TurnSystem turn_sys;

    Texture2D texture_item_spilledcup = LoadTexture("res/items/item_spilledcup.png");
    Texture2D texture_item_stick = LoadTexture("res/items/item_stick.png");
    Texture2D texture_item_apple = LoadTexture("res/items/item_apple.png");

    RenderTexture2D fog_texture = LoadRenderTexture(gsi.window_width, gsi.window_height);
    MapData map_data = {0};

    // Main loop
    while (!WindowShouldClose()) {
        // Handle window resize
        int prev_width = gsi.window_width;
        if (IsWindowResized()) {
            gsi.window_width = GetScreenWidth();
            gsi.window_height = GetScreenHeight();
            camera.offset = {gsi.window_width / 2.0f, gsi.window_height / 2.0f};

            UnloadRenderTexture(fog_texture);
            fog_texture = LoadRenderTexture(gsi.window_width, gsi.window_height);

            camera.zoom *= (static_cast<float>(gsi.window_width) / static_cast<float>(prev_width));
        }

        // Camera controls
        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
            camera.offset = Vector2Add(camera.offset, GetMouseDelta());
        }
        
        float scroll = GetMouseWheelMove();
        if (scroll != 0.0f) {
            camera.zoom += scroll * 0.1f;
            if (camera.zoom <= 0.1f) camera.zoom = 0.1f;
        }

        // Initialize dungeon if needed
        if (!gsi.init && gsi.game_state == GameState::INTRO_DUNGEON) {
            run_enchanted_groves_dungeon(&gsi, &entity_mgr, &item_mgr, &map_data);
            gsi.init = true;
            turn_sys.begin_round();
        }

        // Calculate grid mouse position
        Vector2 world_mouse_pos = GetScreenToWorld2D(GetMousePosition(), camera);
        gsi.grid_mouse_position = {
            floorf(world_mouse_pos.x / TILE_SIZE),
            floorf(world_mouse_pos.y / TILE_SIZE)
        };

        // Update entity animations
        for (auto& ent : entity_mgr.entities) {
            ent.update_animation_state();
            ent.animation.update();
            
            // Handle death fading
            if (ent.is_dead()) {
                ent.increment_fade();
            }
        }

        // Remove faded dead entities (except player)
        for (size_t i = 1; i < entity_mgr.entities.size(); ) {
            if (entity_mgr.entities[i].is_dead() && entity_mgr.entities[i].faded) {
                entity_mgr.remove_entity(static_cast<int>(i));
            } else {
                i++;
            }
        }

        // Update damage popups
        entity_mgr.decrement_notif_timers();

        // === SIMPLE TURN SYSTEM ===
        // Player's turn - wait for input
        if (!entity_mgr.entities.empty() && gsi.cur_turn_entity_index == 0) {
            Entity* player = &entity_mgr.entities[0];
            
            // Only accept input if player is idle
            if (player->state == EntityState::IDLE) {
                Direction player_dir;
                EntityIntent player_intent = control_player(player, &player_dir, 
                                                           &map_data, &entity_mgr, 
                                                           &item_mgr, gsi.grid_mouse_position);
                
                if (player_intent == EntityIntent::MOVE) {
                    player->direction = player_dir;
                    Vector2 target = player->get_tile_infront();
                    int target_col = static_cast<int>(target.x);
                    int target_row = static_cast<int>(target.y);
                    
                    // Check if valid move
                    if (target_col >= 0 && target_col < MAX_COLS && 
                        target_row >= 0 && target_row < MAX_ROWS &&
                        map_data.tiles[target_col][target_row].type != TILE_WALL &&
                        !entity_mgr.any_entity_exists_on_tile(target_col, target_row, player)) {
                        player->state = EntityState::MOVE;
                    }
                } else if (player_intent == EntityIntent::ATTACK) {
                    player->direction = player_dir;
                    player->state = EntityState::ATTACK_MELEE;
                    player->attack_delay = 0.0f;
                }
                
                // If player acted, move to next entity
                if (player->state != EntityState::IDLE) {
                    gsi.cur_turn_entity_index++;
                }
            }
        }
        
        // Enemy turns
        if (gsi.cur_turn_entity_index > 0 && 
            gsi.cur_turn_entity_index < static_cast<int>(entity_mgr.entities.size())) {
            Entity* enemy = &entity_mgr.entities[gsi.cur_turn_entity_index];
            Entity* player = &entity_mgr.entities[0];
            
            if (enemy->state == EntityState::IDLE && !enemy->is_dead()) {
                Direction enemy_dir;
                EntityIntent enemy_intent = decide_enemy_action(enemy, player, &enemy_dir, &map_data);
                
                if (enemy_intent == EntityIntent::MOVE) {
                    enemy->direction = enemy_dir;
                    Vector2 target = enemy->get_tile_infront();
                    int target_col = static_cast<int>(target.x);
                    int target_row = static_cast<int>(target.y);
                    
                    if (target_col >= 0 && target_col < MAX_COLS && 
                        target_row >= 0 && target_row < MAX_ROWS &&
                        map_data.tiles[target_col][target_row].type != TILE_WALL &&
                        !entity_mgr.any_entity_exists_on_tile(target_col, target_row, enemy)) {
                        enemy->state = EntityState::MOVE;
                    }
                } else if (enemy_intent == EntityIntent::ATTACK) {
                    enemy->direction = enemy_dir;
                    enemy->state = EntityState::ATTACK_MELEE;
                    enemy->attack_delay = 0.0f;
                    
                    // Deal damage
                    Vector2 target = enemy->get_tile_infront();
                    int target_idx;
                    if (entity_mgr.any_entity_exists_on_tile(
                        static_cast<int>(target.x), static_cast<int>(target.y), 
                        enemy, &target_idx)) {
                        Entity* target_ent = &entity_mgr.entities[target_idx];
                        target_ent->hp -= enemy->atk;
                    }
                }
                
                gsi.cur_turn_entity_index++;
            }
        }
        
        // Animate all entities
        for (auto& ent : entity_mgr.entities) {
            if (ent.state == EntityState::MOVE) {
                ent.move_forward();
            } else if (ent.state == EntityState::ATTACK_MELEE) {
                ent.attack_delay += GetFrameTime();
                if (ent.attack_delay >= ATTACK_DELAY_DURATION * 2.0f) {
                    ent.reset_state(false);
                }
            }
        }
        
        // Check if all entities finished their turn
        if (gsi.cur_turn_entity_index >= static_cast<int>(entity_mgr.entities.size())) {
            bool all_idle = true;
            for (const auto& ent : entity_mgr.entities) {
                if (ent.state != EntityState::IDLE) {
                    all_idle = false;
                    break;
                }
            }
            
            if (all_idle) {
                gsi.cur_turn_entity_index = 0;
                gsi.cur_turn++;
            }
        }

        // Center camera on player
        if (!entity_mgr.entities.empty()) {
            Entity* player = &entity_mgr.entities[0];
            camera.target = {
                player->position.x * TILE_SIZE + TILE_SIZE / 2.0f,
                player->position.y * TILE_SIZE + TILE_SIZE / 2.0f
            };
        }

        // === RENDERING ===
        BeginDrawing();
        ClearBackground(BLACK);

        BeginMode2D(camera);
        
        // Draw dungeon
        if (map_data.dungeon_texture.id != 0) {
            // Draw the render texture (flipped vertically)
            DrawTextureRec(
                map_data.dungeon_texture.texture,
                {0, 0, 
                 static_cast<float>(map_data.dungeon_texture.texture.width), 
                 static_cast<float>(-map_data.dungeon_texture.texture.height)},
                {0, 0},
                WHITE
            );
        }
        
        // Draw grid mouse highlight
        DrawRectangle(
            static_cast<int>(gsi.grid_mouse_position.x) * TILE_SIZE,
            static_cast<int>(gsi.grid_mouse_position.y) * TILE_SIZE,
            TILE_SIZE, TILE_SIZE, GREEN_SEMI_TRANSPARENT
        );
        
        // Draw items
        if (!entity_mgr.entities.empty()) {
            render_items(&item_mgr, &entity_mgr.entities[0], &map_data,
                        texture_item_spilledcup, texture_item_stick, texture_item_apple);
        }
        
        // Draw entities
        for (auto& ent : entity_mgr.entities) {
            if (ent.texture.id != 0) {
                render_entity(&ent, fonts, &entity_mgr);
            }
        }
        
        EndMode2D();
        
        // Draw fog
        if (!entity_mgr.entities.empty()) {
            render_fog(&entity_mgr.entities[0], &map_data, &fog_texture, 
                      &camera, gsi.window_width, gsi.window_height);
        }
        
        // Draw UI
        if (!entity_mgr.entities.empty()) {
            render_ui(&gsi, &entity_mgr.entities[0], fonts, &item_mgr);
        }
        
        // Draw turn indicator
        const char* turn_text = "YOUR TURN";
        Color turn_color = GREEN;
        
        if (gsi.cur_turn_entity_index > 0) {
            turn_text = "ENEMY TURN";
            turn_color = RED;
        }
        
        DrawTextEx(fonts[0], turn_text, {12, 72}, 32, 1.0f, Fade(BLACK, 0.7f));
        DrawTextEx(fonts[0], turn_text, {10, 70}, 32, 1.0f, turn_color);
        
        EndDrawing();
    }

    // Cleanup
    UnloadRenderTexture(fog_texture);
    UnloadRenderTexture(map_data.dungeon_texture);
    UnloadTexture(texture_item_apple);
    UnloadTexture(texture_item_stick);
    UnloadTexture(texture_item_spilledcup);
    UnloadFont(fonts[0]);
    entity_mgr.clear();
    CloseWindow();

    return 0;
}
