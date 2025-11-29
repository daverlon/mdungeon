#pragma once

#include "types.hpp"
#include "entity.hpp"
#include "dungeon.h"
#include <vector>
#include <algorithm>

enum class TurnPhase {
    DECLARATION,    // Entities declare their intent
    MOVEMENT,       // Batched movement execution
    ACTION,         // Sequential action execution
    COMPLETE        // Round finished
};

enum class EntityIntent {
    NONE,
    MOVE,
    ATTACK,
    SKIP
};

struct EntityAction {
    int entity_index;
    EntityIntent intent;
    Direction move_direction;  // For MOVE intent
    int speed;
};

class TurnSystem {
public:
    TurnPhase current_phase = TurnPhase::DECLARATION;
    int current_move_turn = 0;
    int current_action_index = 0;
    
    std::vector<EntityAction> declared_actions;
    std::vector<int> action_queue;  // Indices into declared_actions, sorted by speed
    
    // Start a new round
    void begin_round();
    
    // Declaration phase
    void declare_action(int entity_index, EntityIntent intent, Direction dir = Direction::DOWN, int speed = 1);
    void finish_declarations();
    
    // Movement phase
    bool has_more_movement();
    void execute_movement_turn(EntityManager* entity_mgr, MapData* map_data);
    
    // Action phase
    bool has_more_actions();
    void execute_next_action(EntityManager* entity_mgr, MapData* map_data);
    
    // Query
    bool is_round_complete() const;
    int get_max_speed() const;
    
private:
    void build_action_queue();
};

