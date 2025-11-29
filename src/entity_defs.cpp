#include "entity_defs.h"
#include "raylib.h"

Entity default_ent_zor() {
	Animation anim = {};
	anim.n_frames = 20;
	
	Entity ent = {};
	ent.ent_type = EntityType::ZOR;
	ent.position = {0.0f, 0.0f};
	ent.texture = LoadTexture("res/zor/zor_spritesheet.png");
	ent.animation = anim;
	ent.state = EntityState::IDLE;
	ent.direction = static_cast<Direction>(GetRandomValue(0, 7));
	ent.lunge_progress = 0.0f;
	ent.cur_move_anim_extra_frame = 0;
	ent.inventory_size = 3;
	ent.inventory_item_count = 0;
	ent.equipped_item_index = 0;
	ent.can_pickup = true;
	ent.original_position = {0.0f, 0.0f};
	ent.can_swap_positions = false;
	ent.n_turn = 0;
	ent.max_turns = 1;
	ent.sync_move = false;
	ent.attack_damage_given = false;
	ent.cur_room = -1;
	ent.found_target = false;
	ent.atk = 3;
	ent.max_hp = 100;
	ent.hp = 100;
	ent.speed = 2;  // Player has speed 2
	return ent;
}

Entity create_fly_entity() {
	Animation anim = {};
	anim.n_frames = 20;

	Entity ent = {};
	ent.ent_type = EntityType::FLY;
	ent.position = {0.0f, 0.0f};
	ent.texture = LoadTexture("res/entities/fly.png");
	ent.animation = anim;
	ent.state = EntityState::IDLE;
	ent.direction = static_cast<Direction>(GetRandomValue(0, 7));
	ent.lunge_progress = 0.0f;
	ent.cur_move_anim_extra_frame = 0;
	ent.inventory_size = 1;
	ent.inventory_item_count = 0;
	ent.equipped_item_index = 0;
	ent.can_pickup = false;
	ent.original_position = {0.0f, 0.0f};
	ent.can_swap_positions = true;
	ent.n_turn = 0;
	ent.max_turns = 1;
	ent.sync_move = false;
	ent.attack_damage_given = false;
	ent.cur_room = -1;
	ent.found_target = false;
	ent.atk = 9;
	ent.max_hp = 11;
	ent.hp = 11;
	ent.speed = 2;  // Fly has speed 2
	return ent;
}

Entity create_fantano_entity() {
	Animation anim = {};
	anim.n_frames = 20;
	anim.max_frame_time = 0.017f;

	Entity ent = {};
	ent.ent_type = EntityType::FANTANO;
	ent.position = {0.0f, 0.0f};
	ent.texture = LoadTexture("res/fantano/fantano_idle.png");
	ent.animation = anim;
	ent.state = EntityState::IDLE;
	ent.direction = static_cast<Direction>(GetRandomValue(0, 7));
	ent.lunge_progress = 0.0f;
	ent.cur_move_anim_extra_frame = 0;
	ent.inventory_size = 1;
	ent.inventory_item_count = 0;
	ent.equipped_item_index = 0;
	ent.can_pickup = false;
	ent.original_position = {0.0f, 0.0f};
	ent.can_swap_positions = true;
	ent.n_turn = 0;
	ent.max_turns = 1;
	ent.sync_move = false;
	ent.attack_damage_given = false;
	ent.cur_room = -1;
	ent.found_target = false;
	ent.atk = 999;
	ent.max_hp = 999;
	ent.hp = 999;
	ent.speed = 1;  // Fantano has speed 1
	return ent;
}

