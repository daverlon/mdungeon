#include "renderer.hpp"
#include "ai.hpp"
#include "raymath.h"
#include <cmath>

constexpr float FOG_AMOUNT = 0.3f;

Vector2 position_to_grid_position(Vector2 pos) {
    Vector2 gridPos = Vector2Multiply(pos, {TILE_SIZE, TILE_SIZE});
    gridPos.x += (TILE_SIZE - SPRITE_SIZE) / 2;
    gridPos.y += (TILE_SIZE - SPRITE_SIZE) / 2;
    gridPos.y -= SPRITE_SIZE / 4;
    return gridPos;
}

void render_entity(Entity* ent, Font* fonts, EntityManager* entity_mgr) {
    Vector2 grid_position = position_to_grid_position(ent->position);

    Color tnt = WHITE;
    if (ent->fade_timer > 0.0f) {
        tnt = Fade(WHITE, 1.0f - (ent->fade_timer / FADE_DURATION));
    }

    DrawCircle(
        grid_position.x + (SPRITE_SIZE / 2.0f),
        grid_position.y + (SPRITE_SIZE / 2.0f) + (SPRITE_SIZE / 4.0f),
        35.0f,
        Fade(BLACK, 0.5f - (ent->fade_timer / FADE_DURATION))
    );

    DrawTextureRec(
        ent->texture,
        {
            static_cast<float>(ent->animation.cur_frame * SPRITE_SIZE), 
            static_cast<float>(ent->animation.y_offset + (static_cast<int>(ent->direction) * SPRITE_SIZE)), 
            SPRITE_SIZE, 
            SPRITE_SIZE
        },
        grid_position,
        tnt
    );

    // Render damage notifications
    for (const auto& popup : entity_mgr->damage_popups) {
        float timer = popup.notif_timer;
        if (timer <= 0.0f) continue;

        int amt = popup.amount;
        Vector2 start = popup.position;
        start = position_to_grid_position(start);
        start = {start.x + TILE_SIZE + TILE_SIZE / 4, start.y + TILE_SIZE};
        Vector2 end = {start.x, start.y - 50};

        float progress = (1.0f - (timer / DAMAGE_NOTIF_DURATION));
        Vector2 pos = Vector2Lerp(start, end, progress);

        float font_size = 20.0f;
        Color clr = ORANGE;
        if (popup.crit) {
            clr = RED;
            font_size += 4.0f;
        }

        DrawTextEx(fonts[0], TextFormat("-%d", amt), 
                   {pos.x + 1, pos.y + 1}, font_size, 1.0f, 
                   Fade(BLACK, 1.0f - progress));
        DrawTextEx(fonts[0], TextFormat("-%d", amt), 
                   {pos.x, pos.y}, font_size, 1.0f, 
                   Fade(clr, 1.0f - progress));
    }
}

void render_ui(GameStateInfo* gsi, Entity* player, Font* fonts, ItemManager* item_mgr) {
    float scaling = gsi->window_width / 1280.0f;
    float font_size = 24.0f * scaling;

    // Turn counter
    {
        char turn_txt[10];
        snprintf(turn_txt, sizeof(turn_txt), "Turn %i", gsi->cur_turn);

        int xx = gsi->window_width / 2.0f - 
                 MeasureTextEx(fonts[0], turn_txt, font_size, 1.0f).x / 2.0f;
        int yy = 30;

        DrawTextEx(fonts[0], turn_txt, {static_cast<float>(xx + 2), static_cast<float>(yy + 2)}, 
                   font_size, 1.0f, Fade(BLACK, 0.7f));
        DrawTextEx(fonts[0], turn_txt, {static_cast<float>(xx), static_cast<float>(yy)}, 
                   font_size, 1.0f, WHITE);
    }

    int y = 30;

    // HP bar
    {
        int w = 300 * scaling;
        int h = 12 * scaling;
        int x = gsi->window_width - w - 30;

        Rectangle hp_bar = {static_cast<float>(x), static_cast<float>(y), 
                           static_cast<float>(w), static_cast<float>(h)};
        int hp_hp = (static_cast<float>(player->hp) / static_cast<float>(player->max_hp)) * hp_bar.width;

        DrawRectangleGradientV(x+1, y, w-2, h, {64, 0, 0, 255}, RED);
        DrawRectangleGradientV(x+1, y, hp_hp-2, h, GREEN, DARKGREEN);
        DrawRectangleRoundedLines(hp_bar, 0.5f, 1.0f, BLACK);

        char txt[10];
        snprintf(txt, sizeof(txt), "%i/%i", player->hp, player->max_hp);

        int yy = y - 1;
        int xx = x + 2;
        DrawTextEx(fonts[0], txt, {static_cast<float>(xx + 2), static_cast<float>(yy + 2)}, 
                   font_size, 1.0f, Fade(BLACK, 0.7f));
        DrawTextEx(fonts[0], txt, {static_cast<float>(xx), static_cast<float>(yy)}, 
                   font_size, 1.0f, WHITE);
    }

    y += 25 * scaling;

    // Item HP bar
    if (player->inventory_item_count > 0) {
        int w = 210 * scaling;
        int h = 12 * scaling;
        int x = gsi->window_width - w - 30;

        int item_i = player->equipped_item_index;
        Item* equipped_item = &player->inventory[item_i];

        Rectangle hp_bar = {static_cast<float>(x), static_cast<float>(y), 
                           static_cast<float>(w), static_cast<float>(h)};
        int hp_hp = (static_cast<float>(equipped_item->hp) / static_cast<float>(player->max_hp)) * hp_bar.width;

        DrawRectangleGradientV(x, y, w, h, {30, 30, 30, 255}, GRAY);
        DrawRectangleGradientV(x, y, hp_hp, h, ORANGE, {255 - 90, 161 - 90, 0, 255});
        DrawRectangleRoundedLines(hp_bar, 0.5f, 2, BLACK);

        const char* item_name = item_mgr->get_item_name(player->inventory[item_i].type);

        DrawTextEx(fonts[0], item_name, {static_cast<float>(x + 4), static_cast<float>(y + 2)}, 
                   font_size, 1.0f, Fade(BLACK, 0.7f));
        DrawTextEx(fonts[0], item_name, {static_cast<float>(x + 2), static_cast<float>(y)}, 
                   font_size, 1.0f, WHITE);
    }

    // Area name
    {
        int xx = 30;
        int yy = 30;

        DrawTextEx(fonts[0], gsi->area_name, {static_cast<float>(xx + 4), static_cast<float>(yy + 2)}, 
                   font_size, 1.0f, Fade(BLACK, 0.7f));
        DrawTextEx(fonts[0], gsi->area_name, {static_cast<float>(xx + 2), static_cast<float>(yy)}, 
                   font_size, 1.0f, WHITE);
    }

    // Inventory
    {
        const int gap = 30 * scaling;
        const int c = player->inventory_item_count;
        int xx = 30;

        for (int i = 0; i < c; i++) {
            const char* name = item_mgr->get_item_name(player->inventory[i].type);
            DrawTextEx(fonts[0], name, 
                       {static_cast<float>(xx), static_cast<float>(y + (i * gap))}, 
                       font_size, 1.0f, WHITE);
        }
    }
}

void render_items(ItemManager* item_mgr, Entity* player, MapData* map_data,
                  Texture2D tex_spilledcup, Texture2D tex_stick, Texture2D tex_apple) {
    for (auto& item : item_mgr->items) {
        // Render all items (visibility check removed for simplicity)

        Texture2D* tex = nullptr;
        switch (item.type) {
            case ItemType::SPILLEDCUP: tex = &tex_spilledcup; break;
            case ItemType::STICK:      tex = &tex_stick; break;
            case ItemType::APPLE:      tex = &tex_apple; break;
            default: continue;
        }

        DrawTextureRec(*tex, {0.0f, 0.0f, SPRITE_SIZE, SPRITE_SIZE}, 
                      position_to_grid_position(item.position), WHITE);
    }
}

void render_fog(Entity* player, MapData* map_data, RenderTexture2D* fog_texture, 
                Camera2D* camera, int /* window_width */, int window_height) {
    BeginTextureMode(*fog_texture);
    BeginBlendMode(BLEND_SUBTRACT_COLORS);
    ClearBackground(Fade(BLACK, FOG_AMOUNT));

    if (player->cur_room != -1) {
        Room* rm = &map_data->rooms[player->cur_room];

        Vector2 tl = {static_cast<float>(rm->x * TILE_SIZE), static_cast<float>(rm->y * TILE_SIZE)};
        tl.x -= TILE_SIZE / 4;
        tl.y -= TILE_SIZE / 4;
        tl = GetWorldToScreen2D(tl, *camera);

        Vector2 br = {static_cast<float>((rm->x + rm->cols) * TILE_SIZE), 
                     static_cast<float>((rm->y + rm->rows) * TILE_SIZE)};
        br = GetWorldToScreen2D(br, *camera);
        br.x += TILE_SIZE / 4;
        br.y += TILE_SIZE / 4;

        Vector2 delta = {br.x - tl.x, br.y - tl.y};
        tl.y += delta.y;

        Rectangle light = {tl.x, window_height - tl.y, delta.x, delta.y};
        DrawRectangleRounded(light, 0.3f, 0.0f, Fade(BLACK, FOG_AMOUNT));
    } else {
        Vector2 pos = {0};

        if (player->state != EntityState::MOVE) {
            pos = Vector2Multiply(player->original_position, {TILE_SIZE, TILE_SIZE});
        } else {
            pos = Vector2Multiply(player->position, {TILE_SIZE, TILE_SIZE});
        }

        pos.x += TILE_SIZE / 2;
        pos.y -= TILE_SIZE / 4;
        Vector2 screen_pos = GetWorldToScreen2D(pos, *camera);

        float circle_radius = TILE_SIZE * pow(map_data->view_distance, 0.5f) * camera->zoom;

        DrawCircle(screen_pos.x, screen_pos.y, circle_radius, Fade(BLACK, FOG_AMOUNT));
    }

    EndBlendMode();
    EndTextureMode();

    DrawTexture(fog_texture->texture, 0, 0, WHITE);
}

