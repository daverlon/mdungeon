#include "turn_system.hpp"
#include "dungeon.h"
#include "vector_utils.hpp"
#include "raymath.h"
#include <cstdio>

void TurnSystem::begin_round() {
    current_phase = TurnPhase::DECLARATION;
    current_move_turn = 0;
    current_action_index = 0;
    declared_actions.clear();
    action_queue.clear();
}

void TurnSystem::declare_action(int entity_index, EntityIntent intent, Direction dir, int speed) {
    EntityAction action;
    action.entity_index = entity_index;
    action.intent = intent;
    action.move_direction = dir;
    action.speed = speed;
    declared_actions.push_back(action);
}

void TurnSystem::finish_declarations() {
    current_phase = TurnPhase::MOVEMENT;
    current_move_turn = 1;
    build_action_queue();
}

int TurnSystem::get_max_speed() const {
    int max_speed = 1;
    for (const auto& action : declared_actions) {
        if (action.intent == EntityIntent::MOVE && action.speed > max_speed) {
            max_speed = action.speed;
        }
    }
    return max_speed;
}

bool TurnSystem::has_more_movement() {
    if (current_phase != TurnPhase::MOVEMENT) return false;
    
    // Check if any entity still needs to move this turn
    int max_speed = get_max_speed();
    return current_move_turn <= max_speed;
}

void TurnSystem::execute_movement_turn(EntityManager* entity_mgr, MapData* map_data) {
    if (current_phase != TurnPhase::MOVEMENT) return;
    
    printf("[Movement Turn %d]\n", current_move_turn);
    
    // Execute all movements for entities whose speed allows them to move this turn
    for (auto& action : declared_actions) {
        if (action.intent != EntityIntent::MOVE) continue;
        if (current_move_turn > action.speed) continue;  // This entity doesn't move this turn
        
        Entity* ent = &entity_mgr->entities[action.entity_index];
        ent->direction = action.move_direction;
        
        Vector2 target = ent->get_tile_infront();
        int target_col = static_cast<int>(target.x);
        int target_row = static_cast<int>(target.y);
        
        // Check if target is valid
        if (target_col < 0 || target_col >= MAX_COLS || target_row < 0 || target_row >= MAX_ROWS) {
            continue;
        }
        
        if (map_data->tiles[target_col][target_row].type == TILE_WALL) {
            continue;
        }
        
        // Check for entity collision
        if (entity_mgr->any_entity_exists_on_tile(target_col, target_row, ent)) {
            continue;
        }
        
        // Execute move
        ent->state = EntityState::MOVE;
        printf("  Entity %d moving to (%d, %d)\n", action.entity_index, target_col, target_row);
    }
    
    current_move_turn++;
    
    // Check if movement phase is complete
    if (!has_more_movement()) {
        current_phase = TurnPhase::ACTION;
        current_action_index = 0;
        printf("[Movement Phase Complete]\n");
    }
}

void TurnSystem::build_action_queue() {
    // Build queue of action indices sorted by speed (highest first)
    // Player always goes first, then interleave by speed
    
    action_queue.clear();
    
    // Separate player and enemies
    std::vector<int> player_actions;
    std::vector<int> enemy_actions;
    
    for (size_t i = 0; i < declared_actions.size(); i++) {
        if (declared_actions[i].intent == EntityIntent::ATTACK) {
            if (declared_actions[i].entity_index == 0) {
                player_actions.push_back(static_cast<int>(i));
            } else {
                enemy_actions.push_back(static_cast<int>(i));
            }
        }
    }
    
    // Sort enemies by speed (descending)
    std::sort(enemy_actions.begin(), enemy_actions.end(), [this](int a, int b) {
        return declared_actions[a].speed > declared_actions[b].speed;
    });
    
    // Interleave: Player action, then enemies by speed
    // For multi-action entities (speed > 1), distribute actions evenly
    int max_actions = 0;
    for (const auto& action : declared_actions) {
        if (action.intent == EntityIntent::ATTACK) {
            max_actions = std::max(max_actions, action.speed);
        }
    }
    
    for (int turn = 0; turn < max_actions; turn++) {
        // Player action (if they have actions left)
        for (int player_idx : player_actions) {
            if (turn < declared_actions[player_idx].speed) {
                action_queue.push_back(player_idx);
            }
        }
        
        // Enemy actions (if they have actions left)
        for (int enemy_idx : enemy_actions) {
            if (turn < declared_actions[enemy_idx].speed) {
                action_queue.push_back(enemy_idx);
            }
        }
    }
}

bool TurnSystem::has_more_actions() {
    if (current_phase != TurnPhase::ACTION) return false;
    return current_action_index < static_cast<int>(action_queue.size());
}

void TurnSystem::execute_next_action(EntityManager* entity_mgr, MapData* map_data) {
    if (!has_more_actions()) {
        current_phase = TurnPhase::COMPLETE;
        return;
    }
    
    int action_idx = action_queue[current_action_index];
    EntityAction& action = declared_actions[action_idx];
    Entity* ent = &entity_mgr->entities[action.entity_index];
    
    printf("[Action %d] Entity %d executing %s\n", current_action_index, 
           action.entity_index, action.intent == EntityIntent::ATTACK ? "ATTACK" : "ACTION");
    
    if (action.intent == EntityIntent::ATTACK) {
        Vector2 target = ent->get_tile_infront();
        int target_idx;
        
        if (entity_mgr->any_entity_exists_on_tile(
            static_cast<int>(target.x), static_cast<int>(target.y), ent, &target_idx)) {
            
            Entity* target_ent = &entity_mgr->entities[target_idx];
            ent->state = EntityState::ATTACK_MELEE;
            ent->attack_delay = 0.0f;
            
            // Deal damage after delay
            if (!ent->attack_damage_given) {
                target_ent->hp -= ent->atk;
                ent->attack_damage_given = true;
                printf("  Entity %d attacks Entity %d for %d damage (HP: %d/%d)\n",
                       action.entity_index, target_idx, ent->atk, target_ent->hp, target_ent->max_hp);
            }
        }
    }
    
    current_action_index++;
    
    if (!has_more_actions()) {
        current_phase = TurnPhase::COMPLETE;
        printf("[Action Phase Complete]\n");
    }
}

bool TurnSystem::is_round_complete() const {
    return current_phase == TurnPhase::COMPLETE;
}

