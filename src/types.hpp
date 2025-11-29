#pragma once

#include "raylib.h"
#include <vector>
#include <array>

// Constants
constexpr float SPRITE_SIZE = 256.0f;
constexpr int TILE_SIZE = 100;
constexpr float GRID_MOVESPEED = 4.0f;
constexpr int MAX_INSTANCES = 32;
constexpr int INVENTORY_SIZE = 32;
constexpr float FADE_DURATION = 0.5f;
constexpr float DAMAGE_NOTIF_DURATION = 1.0f;
constexpr float ATTACK_DELAY_DURATION = 0.1f;
constexpr int MOVE_ANIMATION_EXTRA_FRAMES = 3;
constexpr int MAX_DAMAGE_POPUPS = 32;

// Enums
enum class EntityState {
    IDLE,
    MOVE,
    ATTACK_MELEE,
    SKIP_TURN
};

enum class ItemType {
    NOTHING,
    APPLE,
    SPILLEDCUP,
    STICK
};

enum class ItemCategory {
    NOTHING,
    WEAPON,
    CONSUMABLE
};

enum class GameState {
    DEFAULT,
    INTRO_DUNGEON,
    ADVANCED_DUNGEON
};

enum class EntityType {
    NOTHING,
    ZOR,
    FANTANO,
    CYHAR,
    FLY
};

enum class Direction {
    DOWN,
    DOWNRIGHT,
    RIGHT,
    UPRIGHT,
    UP,
    UPLEFT,
    LEFT,
    DOWNLEFT
};

// Forward declarations
struct Item;
struct Entity;
struct Animation;
struct DamagePopup;
struct GameStateInfo;

// Item
struct Item {
    ItemType type = ItemType::NOTHING;
    ItemCategory cat = ItemCategory::NOTHING;
    Vector2 position = {0, 0};
    int hp = 100;
};

// Animation with methods
struct Animation {
    int y_offset = 0;
    int cur_frame = 0;
    float cur_frame_time = 0.0f;
    float max_frame_time = 0.0f;
    int n_frames = 0;
    
    // Methods
    void update();
    void switch_to_idle_y_offset(int& extra_frame_counter);
};

// Entity with methods
struct Entity {
    EntityType ent_type = EntityType::NOTHING;
    Vector2 position = {0, 0};
    Texture2D texture = {};

    Animation animation = {};
    EntityState state = EntityState::IDLE;
    Direction direction = Direction::DOWN;
    float lunge_progress = 0.0f;
    int cur_move_anim_extra_frame = 0;

    std::array<Item, INVENTORY_SIZE> inventory = {};
    int inventory_size = 0;
    int inventory_item_count = 0;
    int equipped_item_index = 0;
    bool can_pickup = false;
    bool prevent_pickup = false;
    bool prevent_drop = false;

    Vector2 original_position = {0, 0};
    bool can_swap_positions = false;

    int n_turn = 0;
    int max_turns = 1;
    bool sync_move = false;
    bool is_swapping = false;

    bool attack_damage_given = false;
    int cur_room = -1;
    bool found_target = false;
    bool under_attack = false;

    int atk = 0;
    int max_hp = 0;
    int hp = 0;
    int speed = 1;  // Determines action order and move frequency

    bool faded = false;
    float fade_timer = 0.0f;

    float attack_delay = 0.0f;
    bool crit = false;
    
    // Methods
    void set_position(Vector2 pos);
    Vector2 get_tile_infront() const;
    Vector2 get_active_position() const;
    bool reached_destination() const;
    void reset_state(bool use_turn);
    void move_forward();
    void increment_fade();
    bool is_dead() const;
    bool finished_turn() const;
    void update_animation_state();
};

// Damage popup
struct DamagePopup {
    float notif_timer = 0.0f;
    int amount = 0;
    Vector2 position = {0, 0};
    bool crit = false;
    
    // Methods
    void update();
    bool is_expired() const;
};

// Game state
struct GameStateInfo {
    int window_width = 1280;
    int window_height = 720;
    GameState game_state = GameState::DEFAULT;
    bool init = false;
    int cur_turn_entity_index = 0;
    int cur_turn = 0;
    Vector2 grid_mouse_position = {0, 0};
    char area_name[32] = "";
};
