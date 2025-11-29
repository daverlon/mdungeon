#include "combat.hpp"
#include "item.hpp"
#include "raymath.h"
#include <cstdio>
#include <cmath>

void lunge_entity(Entity* ent, float lunge_distance, float lunge_speed) {
    const Vector2 movement = direction_to_vector2(ent->direction);
    float lunge_distance_this_frame = lunge_speed * GetFrameTime();

    if (ent->lunge_progress < lunge_distance / 2) {
        ent->position = Vector2Add(ent->position, 
                                   Vector2Scale(movement, lunge_distance_this_frame));
    } else {
        ent->position = Vector2Subtract(ent->position, 
                                       Vector2Scale(movement, lunge_distance_this_frame));
    }

    ent->lunge_progress += lunge_distance_this_frame;

    if (ent->lunge_progress >= lunge_distance) {
        ent->lunge_progress = 0.0f;
        ent->state = EntityState::IDLE;
        ent->position = ent->original_position;
        reset_entity_state(ent, true);
    }
}

static int value_variation(float value, int percentage) {
    int v = GetRandomValue(-percentage, percentage);
    float vf = 1.0f + (v / 100.0f);
    float fval = roundf(value) * vf;
    return static_cast<int>(roundf(fval));
}

int get_melee_attack_damage(Entity* ent, int* self_damage, bool* crit) {
    float damage = static_cast<float>(ent->atk);

    if (ent->inventory_item_count <= 0) return static_cast<int>(roundf(damage));

    switch (ent->inventory[ent->equipped_item_index].type) {
        case ItemType::NOTHING:
            if (GetRandomValue(0, 9) == 0) {
                damage *= 1.7f;
                *crit = true;
            }
            break;
        case ItemType::APPLE:
            damage += 5.0f;
            *self_damage = 100;
            break;
        case ItemType::SPILLEDCUP:
            damage += 4.0f;
            *self_damage = 100;
            break;
        case ItemType::STICK:
            damage *= 2.5f;
            if (GetRandomValue(0, 2) == 0) {
                damage *= 1.7f;
                *crit = true;
            }
            *self_damage = GetRandomValue(45, 50);
            break;
        default:
            break;
    }

    damage = value_variation(damage, 5);
    return static_cast<int>(damage);
}

void apply_damage(Entity* to, Entity* from, int amount, bool change_direction, 
                  bool crit, EntityManager* entity_mgr) {
    printf("Damage: %i\n", amount);
    to->hp -= amount;

    Vector2 direction = Vector2Clamp(
        Vector2Subtract(from->original_position, to->original_position),
        {-1.0f, -1.0f},
        {1.0f, 1.0f}
    );

    if (change_direction && to->state == EntityState::IDLE && 
        !Vector2Equals(direction, {0.0f, 0.0f})) {
        to->direction = vector_to_direction(direction);
    }

    from->attack_damage_given = true;
    to->found_target = true;

    for (auto& popup : entity_mgr->damage_popups) {
        if (popup.notif_timer > 0.0f) continue;

        popup.notif_timer = DAMAGE_NOTIF_DURATION;
        popup.amount = amount;
        popup.position = to->original_position;
        popup.crit = crit;
        break;
    }
}

void process_attack(Entity* ent, EntityManager* entity_mgr) {
    if (ent->state != EntityState::ATTACK_MELEE) return;

    Vector2 tile = get_tile_infront_entity(ent);
    int id = 0;
    
    if (entity_mgr->any_entity_exists_on_tile(tile.x, tile.y, nullptr, &id)) {
        if (!ent->attack_damage_given && ent->animation.cur_frame > 7) {
            int self_damage = 0;
            bool crit = false;
            int damage = get_melee_attack_damage(ent, &self_damage, &crit);

            apply_damage(&entity_mgr->entities[id], ent, damage, true, crit, entity_mgr);
            ent->inventory[ent->equipped_item_index].hp -= self_damage;
        }
    }
    
    if (ent->inventory[ent->equipped_item_index].type != ItemType::NOTHING && 
        ent->inventory[ent->equipped_item_index].hp <= 0) {
        delete_item_from_inventory(ent, ent->equipped_item_index);
    }
}

void process_entity_state(Entity* ent, EntityManager* entity_mgr) {
    switch (ent->state) {
        case EntityState::IDLE:
            break;
        case EntityState::SKIP_TURN:
            reset_entity_state(ent, true);
            break;
        case EntityState::MOVE:
            move_entity_forward(ent);
            break;
        case EntityState::ATTACK_MELEE:
            if (ent->attack_delay < ATTACK_DELAY_DURATION) {
                if (ent->animation.cur_frame != 0) {
                    ent->animation.cur_frame = 0;
                }
                ent->attack_delay += GetFrameTime();
                break;
            }
            process_attack(ent, entity_mgr);
            switch (ent->ent_type) {
                case EntityType::ZOR:
                    lunge_entity(ent, 1.2f, 2.9f);
                    break;
                case EntityType::FLY:
                    lunge_entity(ent, 1.4f, 3.0f);
                    break;
                default:
                    lunge_entity(ent, 1.0f, 2.5f);
                    break;
            }
            break;
        default:
            break;
    }
}

