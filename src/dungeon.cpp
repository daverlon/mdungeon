#include <cstdio>
#include <vector>
#include <algorithm>
#include "raylib.h"
#include "dungeon.h"

constexpr int PADDING = 10;

// Helper: Calculate room center
struct Point2D {
    int x, y;
};

static Point2D get_room_center(const Room& room) {
    return {room.x + room.cols / 2, room.y + room.rows / 2};
}

// Helper: Check if point is on room edge
static bool is_on_room_edge(int col, int row, const Room& room) {
    bool in_horizontal_range = col > room.x && col < room.x + room.cols - 1;
    bool in_vertical_range = row > room.y && row < room.y + room.rows - 1;
    
    bool on_top_edge = in_horizontal_range && row == room.y;
    bool on_bottom_edge = in_horizontal_range && row == room.y + room.rows - 1;
    bool on_left_edge = in_vertical_range && col == room.x;
    bool on_right_edge = in_vertical_range && col == room.x + room.cols - 1;
    
    return on_top_edge || on_bottom_edge || on_left_edge || on_right_edge;
}

// Helper: Move one step towards target
static void move_towards(int& current, int target) {
    if (current < target) {
        current++;
    } else if (current > target) {
        current--;
    }
}

// Connect two rooms with a corridor
void connect_rooms(Room* room1, Room* room2, TileData tiles[MAX_COLS][MAX_ROWS], int bend_chance) {
    Point2D center1 = get_room_center(*room1);
    Point2D center2 = get_room_center(*room2);
    
    int col = center1.x;
    int row = center1.y;
    
    while (col != center2.x || row != center2.y) {
        TileType current_type = tiles[col][row].type;
        
        if (current_type == TILE_WALL) {
            tiles[col][row].type = TILE_CORRIDOR;
        } else if (current_type == TILE_FLOOR) {
            // Mark room entrances where corridors meet rooms
            if (is_on_room_edge(col, row, *room1) || is_on_room_edge(col, row, *room2)) {
                tiles[col][row].type = TILE_ROOM_ENTRANCE;
            }
        }
        
        // Move towards destination with optional random bends
        if (bend_chance > 0 && GetRandomValue(0, bend_chance) == 0) {
            // Move vertically
            move_towards(row, center2.y);
        } else {
            // Move horizontally first, then vertically
            if (col != center2.x) {
                move_towards(col, center2.x);
            } else {
                move_towards(row, center2.y);
            }
        }
    }
    
    room1->n_corridors++;
    room2->n_corridors++;
}

// Fill room tiles with floor
void generate_rooms(MapData* map_data) {
    for (int i = 0; i < map_data->n_sectors; i++) {
        const Room& room = map_data->rooms[i];
        printf("Room %i: [%i, %i, %i, %i]\n", i, room.x, room.y, room.cols, room.rows);
        
        for (int col = room.x; col < room.x + room.cols; col++) {
            for (int row = room.y; row < room.y + room.rows; row++) {
                map_data->tiles[col][row].type = TILE_FLOOR;
            }
        }
    }
}

// Find which room contains a position
int get_room_id_at_position(int x, int y, MapData* map_data) {
    for (int i = 0; i < map_data->n_sectors; i++) {
        const Room& room = map_data->rooms[i];
        if (x >= room.x && x <= room.x + room.cols &&
            y >= room.y && y <= room.y + room.rows) {
            return i;
        }
    }
    return -1;
}

// Initialize map with walls
static void init_tiles(TileData tiles[MAX_COLS][MAX_ROWS]) {
    for (int col = 0; col < MAX_COLS; col++) {
        for (int row = 0; row < MAX_ROWS; row++) {
            tiles[col][row].type = TILE_WALL;
            tiles[col][row].found = false;
            tiles[col][row].reserved = false;
        }
    }
}

// Create a room or dummy room in a sector
static Room create_room_in_sector(int sector_x, int sector_y, const MapGenerationConfig& config) {
    int sector_cols = config.sector_cols;
    int sector_rows = config.sector_rows;
    
    bool is_dummy = (config.dummy_chance > 0) && (GetRandomValue(0, config.dummy_chance) == 0);
    
    if (is_dummy) {
        // Create a 1x1 dummy room (corridor junction point)
        int dummy_x = GetRandomValue(sector_x * sector_cols, (sector_x + 1) * sector_cols - 1);
        int dummy_y = GetRandomValue(sector_y * sector_rows, (sector_y + 1) * sector_rows - 1);
        printf("Spawn dummy room at %i, %i\n", dummy_x, dummy_y);
        return {dummy_x, dummy_y, 1, 1, 0};
    } else {
        // Create a normal room
        int room_width = GetRandomValue(config.room_width_min, config.room_width_max);
        int room_height = GetRandomValue(config.room_height_min, config.room_height_max);
        
        int room_x = GetRandomValue(sector_x * sector_cols, (sector_x + 1) * sector_cols - room_width);
        int room_y = GetRandomValue(sector_y * sector_rows, (sector_y + 1) * sector_rows - room_height);
        
        printf("Spawn room in sector [%i, %i]: pos [%i, %i], size [%i, %i]\n", 
               sector_x, sector_y, room_x, room_y, room_width, room_height);
        return {room_x, room_y, room_width, room_height, 0};
    }
}

// Check if a room needs more corridors (dead-end prevention)
static bool needs_corridor(const Room& room) {
    bool is_dummy = (room.cols == 1 && room.rows == 1);
    return room.n_corridors == 0 || (is_dummy && room.n_corridors < 2);
}

// Connect all rooms with corridors
static void connect_all_rooms(MapData* map_data, const MapGenerationConfig& config) {
    // First pass: ensure every room has at least one corridor
    for (int i = 0; i < map_data->n_sectors; i++) {
        for (int j = i + 1; j < map_data->n_sectors; j++) {
            Room* room1 = &map_data->rooms[i];
            Room* room2 = &map_data->rooms[j];
            
            if (needs_corridor(*room1) || needs_corridor(*room2)) {
                printf("Connecting room %i -> %i (ensuring connectivity)\n", i, j);
                connect_rooms(room1, room2, map_data->tiles, config.corridor_bend_chance);
            }
        }
    }
    
    // Second pass: add extra corridors for variety
    if (config.extra_corridor_chance > 0) {
        for (int i = 0; i < map_data->n_sectors; i++) {
            for (int j = i + 1; j < map_data->n_sectors; j++) {
                if (GetRandomValue(0, config.extra_corridor_chance) == 0) {
                    Room* room1 = &map_data->rooms[i];
                    Room* room2 = &map_data->rooms[j];
                    printf("Connecting room %i -> %i (extra corridor)\n", i, j);
                    connect_rooms(room1, room2, map_data->tiles, config.corridor_bend_chance);
                }
            }
        }
    }
    
    // Third pass: force dead-end dummy rooms to have at least 2 corridors
    for (int i = 0; i < map_data->n_sectors; i++) {
        for (int j = i + 1; j < map_data->n_sectors; j++) {
            Room* room1 = &map_data->rooms[i];
            Room* room2 = &map_data->rooms[j];
            
            bool room1_is_dead_end = (room1->cols == 1 && room1->rows == 1) && room1->n_corridors < 2;
            bool room2_is_dead_end = (room2->cols == 1 && room2->rows == 1) && room2->n_corridors < 2;
            
            if (room1_is_dead_end || room2_is_dead_end) {
                printf("[Dead-end fix] Forcing connection between room %i and room %i\n", i, j);
                connect_rooms(room1, room2, map_data->tiles, config.corridor_bend_chance);
            }
        }
    }
}

// Main map generation function
MapData generate_map(MapGenerationConfig config) {
    MapData map_data = {};
    
    // Calculate map dimensions
    map_data.n_sectors = config.n_sectors_x * config.n_sectors_y;
    map_data.cols = config.sector_cols * config.n_sectors_x + 2 * PADDING;
    map_data.rows = config.sector_rows * config.n_sectors_y + 2 * PADDING;
    
    // Validate dimensions
    if (map_data.cols > MAX_COLS) {
        printf("Error: Map cols (%i) exceeds MAX_COLS (%i)\n", map_data.cols, MAX_COLS);
    }
    if (map_data.rows > MAX_ROWS) {
        printf("Error: Map rows (%i) exceeds MAX_ROWS (%i)\n", map_data.rows, MAX_ROWS);
    }
    
    printf("Generating map: %i sectors (%ix%i), size %ix%i\n", 
           map_data.n_sectors, config.n_sectors_x, config.n_sectors_y, 
           map_data.cols, map_data.rows);
    
    // Initialize tiles
    init_tiles(map_data.tiles);
    
    // Generate rooms in each sector
    int room_index = 0;
    for (int sector_x = 0; sector_x < config.n_sectors_x; sector_x++) {
        for (int sector_y = 0; sector_y < config.n_sectors_y; sector_y++) {
            map_data.rooms[room_index] = create_room_in_sector(sector_x, sector_y, config);
            room_index++;
        }
    }
    
    // Apply padding offset to all rooms
    for (int i = 0; i < map_data.n_sectors; i++) {
        map_data.rooms[i].x += PADDING;
        map_data.rooms[i].y += PADDING;
    }
    
    // Fill rooms with floor tiles
    generate_rooms(&map_data);
    
    // Connect rooms with corridors
    connect_all_rooms(&map_data, config);
    
    // Regenerate rooms to ensure floor tiles are correct after corridor generation
    generate_rooms(&map_data);
    
    // Print summary
    printf("Map generation complete: %ix%i\n", map_data.cols, map_data.rows);
    for (int i = 0; i < map_data.n_sectors; i++) {
        printf("Room %i: %i corridors\n", i, map_data.rooms[i].n_corridors);
    }
    
    return map_data;
}

// Debug: Print map to console
void print_map(int cols, int rows, TileData tiles[MAX_COLS][MAX_ROWS]) {
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            printf("%d ", tiles[col][row].type);
        }
        printf("\n");
    }
}
