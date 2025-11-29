#include "ai.hpp"
#include "vector_utils.hpp"
#include "pathfinding.h"
#include "dungeon.h"
#include "raymath.h"
#include <cmath>

// AI: Use pathfinding to move toward player, attack if adjacent
EntityIntent decide_enemy_action(const Entity* enemy, const Entity* player, 
                                  Direction* out_direction, MapData* map_data) {
    Vector2 enemy_pos = enemy->original_position;
    Vector2 player_pos = player->original_position;
    
    float dx = player_pos.x - enemy_pos.x;
    float dy = player_pos.y - enemy_pos.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    
    // If adjacent (distance ~= 1), attack
    if (distance <= 1.5f) {
        // Face the player
        *out_direction = vector_to_direction({dx, dy});
        return EntityIntent::ATTACK;
    }
    
    // Use pathfinding to navigate toward player
    Point src = {static_cast<int>(enemy_pos.x), static_cast<int>(enemy_pos.y)};
    Point dest = {static_cast<int>(player_pos.x), static_cast<int>(player_pos.y)};
    
    PathList path = {nullptr, 0, false};
    astar_through_ents(map_data, &path, src, dest, false);
    
    if (path.length > 0 && !path.unreachable) {
        // Get the first step in the path
        Point next_step = path.path[path.length - 1];
        
        // Calculate direction to next step
        float step_dx = next_step.x - enemy_pos.x;
        float step_dy = next_step.y - enemy_pos.y;
        
        *out_direction = vector_to_direction({step_dx, step_dy});
        
        freePathList(&path);
        return EntityIntent::MOVE;
    }
    
    freePathList(&path);
    
    // Fallback: move directly toward player
    if (std::abs(dx) > std::abs(dy)) {
        *out_direction = (dx > 0) ? Direction::RIGHT : Direction::LEFT;
    } else {
        *out_direction = (dy > 0) ? Direction::DOWN : Direction::UP;
    }
    
    return EntityIntent::MOVE;
}
