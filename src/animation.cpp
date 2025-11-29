#include "animation.hpp"
#include "vector_utils.hpp"
#include "raymath.h"

// Animation methods
void Animation::update() {
    cur_frame_time += GetFrameTime();

    int frames_to_advance = static_cast<int>(cur_frame_time / max_frame_time);
    cur_frame_time -= frames_to_advance * max_frame_time;
    cur_frame = (cur_frame + frames_to_advance) % n_frames;

    if (cur_frame % n_frames == 0) {
        cur_frame = 0;
    }
}

void Animation::switch_to_idle_y_offset(int& extra_frame_counter) {
    if (y_offset != 0) {
        extra_frame_counter++;
    }
    if (extra_frame_counter >= MOVE_ANIMATION_EXTRA_FRAMES) {
        y_offset = 0;
    }
}

// Entity animation state update
void Entity::update_animation_state() {
    switch (ent_type) {
        case EntityType::ZOR:
            switch (state) {
                case EntityState::IDLE:
                    animation.max_frame_time = 0.020f;
                    animation.switch_to_idle_y_offset(cur_move_anim_extra_frame);
                    break;
                case EntityState::MOVE:
                    animation.max_frame_time = 0.030f;
                    animation.y_offset = 2048;
                    break;
                case EntityState::ATTACK_MELEE:
                    if (attack_delay > ATTACK_DELAY_DURATION) {
                        animation.max_frame_time = 0.023f;
                        animation.y_offset = 2048 + 2048;
                    }
                    break;
                default:
                    break;
            }
            break;
            
        case EntityType::FANTANO:
            switch (state) {
                case EntityState::IDLE:
                    animation.max_frame_time = 0.017f;
                    animation.switch_to_idle_y_offset(cur_move_anim_extra_frame);
                    break;
                default:
                    break;
            }
            break;
            
        case EntityType::CYHAR:
            switch (state) {
                case EntityState::IDLE:
                    animation.max_frame_time = 0.019f;
                    animation.switch_to_idle_y_offset(cur_move_anim_extra_frame);
                    break;
                default:
                    break;
            }
            break;
            
        case EntityType::FLY:
            switch (state) {
                case EntityState::IDLE:
                    animation.max_frame_time = 0.037f;
                    animation.switch_to_idle_y_offset(cur_move_anim_extra_frame);
                    break;
                case EntityState::ATTACK_MELEE:
                    if (attack_delay > ATTACK_DELAY_DURATION) {
                        animation.max_frame_time = 0.010f;
                        animation.y_offset = 2048;
                    }
                    break;
                default:
                    break;
            }
            break;
            
        default:
            break;
    }

    if (state == EntityState::MOVE) {
        cur_move_anim_extra_frame = 0;
    }
}

// Entity position/state methods
void Entity::set_position(Vector2 pos) {
    position = pos;
    original_position = pos;
}

Vector2 Entity::get_tile_infront() const {
    return Vector2Add(original_position, direction_to_vector2(direction));
}

Vector2 Entity::get_active_position() const {
    if (state == EntityState::MOVE || is_swapping) {
        return get_tile_infront();
    }
    return original_position;
}

bool Entity::reached_destination() const {
    return Vector2Equals(position, original_position);
}

void Entity::reset_state(bool use_turn) {
    state = EntityState::IDLE;
    attack_delay = 0.0f;
    if (use_turn) {
        n_turn++;
        attack_damage_given = false;
    }
    is_swapping = false;
}

void Entity::move_forward() {
    const Vector2 movement = direction_to_vector2(direction);
    const Vector2 targ = Vector2Add(original_position, movement);

    float distance_to_target = Vector2Distance(position, targ);
    float max_move_distance = GetFrameTime() * 
        (IsKeyDown(KEY_LEFT_SHIFT) ? GRID_MOVESPEED * 2 : GRID_MOVESPEED);

    if (max_move_distance >= distance_to_target) {
        position = targ;
        original_position = position;
        reset_state(true);
    } else {
        position.x += movement.x * max_move_distance;
        position.y += movement.y * max_move_distance;
    }
}

void Entity::increment_fade() {
    fade_timer += GetFrameTime();
    if (fade_timer >= FADE_DURATION) {
        faded = true;
    }
}

bool Entity::is_dead() const {
    return hp <= 0;
}

bool Entity::finished_turn() const {
    if (is_dead()) {
        return faded;
    }
    return (state == EntityState::IDLE && n_turn >= max_turns);
}

// DamagePopup methods
void DamagePopup::update() {
    if (notif_timer >= 0.0f) {
        notif_timer -= GetFrameTime();
    }
}

bool DamagePopup::is_expired() const {
    return notif_timer < 0.0f;
}

// Legacy compatibility functions
void update_animation(Animation* anim) {
    anim->update();
}

void update_animation_state(Entity* ent) {
    ent->update_animation_state();
}
