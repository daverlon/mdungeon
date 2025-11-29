#include <cstdio>
#include <vector>
#include <queue>
#include <algorithm>
#include <cmath>
#include <limits>
#include "raylib.h"
#include "raymath.h"
#include "pathfinding.h"

extern bool any_entity_exists_on_tile(int col, int row, const EntityData* entity_data, Entity* ignore, int* out);
extern Vector2 get_tile_infront_entity(const Entity* ent);

// Helper functions
static Vector2 point_to_vector2(Point p) {
    return {static_cast<float>(p.x), static_cast<float>(p.y)};
}

static bool is_valid(Point p, int cols, int rows) {
    return p.x >= 0 && p.x < cols && p.y >= 0 && p.y < rows;
}

static bool is_unblocked(MapData* map, Point p) {
    return map->tiles[p.x][p.y].type != TILE_WALL;
}

static bool is_destination(Point current, Point dest) {
    return current.x == dest.x && current.y == dest.y;
}

static int calculate_h_value(Point current, Point dest) {
    return std::abs(current.x - dest.x) + std::abs(current.y - dest.y);
}

// Node for A* with comparison operator for priority queue
struct AStarNode {
    Point pos;
    Point parent;
    int f, g, h;
    
    bool operator>(const AStarNode& other) const {
        return f > other.f;
    }
};

// Trace path from destination back to source
static void trace_path(const std::vector<std::vector<Node>>& node_details, Point dest, PathList* path_list) {
    std::vector<Point> path;
    Point current = dest;
    
    // Backtrack from destination to source
    while (true) {
        const Node& node = node_details[current.y][current.x];
        if (node.parent.x == current.x && node.parent.y == current.y) {
            break;  // Reached source
        }
        path.push_back({node.parent.x, node.parent.y});
        current = node.parent;
    }
    
    // Convert to PathList format
    if (!path.empty()) {
        path_list->length = static_cast<int>(path.size());
        path_list->path = static_cast<Point*>(malloc(path.size() * sizeof(Point)));
        for (size_t i = 0; i < path.size(); i++) {
            path_list->path[i] = path[i];
        }
    }
}

// Check if entity blocks this position
static bool is_blocked_by_entity(Point pos, const EntityData* entity_data, Entity* src_ent) {
    for (int i = 0; i < entity_data->entity_counter; i++) {
        const Entity* e = &entity_data->entities[i];
        if (e == src_ent) continue;
        
        Vector2 entity_pos = (e->state == EntityState::MOVE) 
            ? get_tile_infront_entity(e) 
            : e->original_position;
        
        if (Vector2Equals(entity_pos, point_to_vector2(pos))) {
            return true;
        }
    }
    return false;
}

// Core A* implementation
static void astar_impl(MapData* map, PathList* path_list, Point src, Point dest, 
                       bool cut_world_corners, const EntityData* entity_data = nullptr, 
                       Entity* src_ent = nullptr) {
    // Validate inputs
    if (!is_valid(src, map->cols, map->rows) || !is_valid(dest, map->cols, map->rows)) {
        printf("Invalid source or destination\n");
        return;
    }
    
    if (!is_unblocked(map, src) || !is_unblocked(map, dest)) {
        printf("Source or destination is blocked\n");
        return;
    }
    
    if (is_destination(src, dest)) {
        return;
    }
    
    // Initialize data structures
    std::vector<std::vector<bool>> closed_list(map->cols, std::vector<bool>(map->rows, false));
    std::vector<std::vector<Node>> node_details(map->rows, std::vector<Node>(map->cols));
    
    constexpr int INF = std::numeric_limits<int>::max();
    for (int row = 0; row < map->rows; row++) {
        for (int col = 0; col < map->cols; col++) {
            node_details[row][col] = {{col, row}, {-1, -1}, INF, INF, INF};
        }
    }
    
    // Initialize source node
    node_details[src.y][src.x] = {{src.x, src.y}, {src.x, src.y}, 0, 0, 0};
    
    // Priority queue for open list (min-heap based on f value)
    std::priority_queue<AStarNode, std::vector<AStarNode>, std::greater<AStarNode>> open_list;
    open_list.push({{src.x, src.y}, {src.x, src.y}, 0, 0, 0});
    
    // Neighbor offsets (8-directional)
    constexpr int dx[] = {-1, 0, 1, -1, 1, -1, 0, 1};
    constexpr int dy[] = {-1, -1, -1, 0, 0, 1, 1, 1};
    
    while (!open_list.empty()) {
        AStarNode current_node = open_list.top();
        open_list.pop();
        Point current = current_node.pos;
        
        // Skip if already processed
        if (closed_list[current.x][current.y]) {
            continue;
        }
        
        closed_list[current.x][current.y] = true;
        
        // Check if destination reached
        if (is_destination(current, dest)) {
            trace_path(node_details, dest, path_list);
            return;
        }
        
        // Explore neighbors
        for (int dir = 0; dir < 8; dir++) {
            Point neighbor = {current.x + dx[dir], current.y + dy[dir]};
            
            if (!is_valid(neighbor, map->cols, map->rows) || 
                !is_unblocked(map, neighbor) ||
                closed_list[neighbor.x][neighbor.y]) {
                continue;
            }
            
            // Check diagonal corner cutting
            bool is_diagonal = (dx[dir] != 0 && dy[dir] != 0);
            if (!cut_world_corners && is_diagonal) {
                Point side1 = {current.x + dx[dir], current.y};
                Point side2 = {current.x, current.y + dy[dir]};
                if (!is_unblocked(map, side1) || !is_unblocked(map, side2)) {
                    continue;
                }
            }
            
            // Check entity blocking (if entity data provided)
            if (entity_data && src_ent && is_blocked_by_entity(neighbor, entity_data, src_ent)) {
                continue;
            }
            
            // Calculate costs
            int g_new = node_details[current.y][current.x].g + (is_diagonal ? 14 : 10);  // 1.4 * 10 for diagonal
            int h_new = calculate_h_value(neighbor, dest) * 10;  // Scale heuristic
            int f_new = g_new + h_new;
            
            // Update if better path found
            if (f_new < node_details[neighbor.y][neighbor.x].f) {
                node_details[neighbor.y][neighbor.x] = {
                    {neighbor.x, neighbor.y},
                    {current.x, current.y},
                    f_new, g_new, h_new
                };
                open_list.push({{neighbor.x, neighbor.y}, {current.x, current.y}, f_new, g_new, h_new});
            }
        }
    }
    
    // No path found
    path_list->unreachable = true;
}

// Public API functions
void astar_around_ents(MapData* map, EntityData* entity_data, PathList* path_list, 
                       Point src, Point dest, Entity* src_ent, bool cut_world_corners) {
    astar_impl(map, path_list, src, dest, cut_world_corners, entity_data, src_ent);
}

void astar_through_ents(MapData* map, PathList* pathList, Point src, Point dest, bool cut_world_corners) {
    astar_impl(map, pathList, src, dest, cut_world_corners, nullptr, nullptr);
}

void freePathList(PathList* pathList) {
    free(pathList->path);
    pathList->path = nullptr;
    pathList->length = 0;
}

bool isInPathList(PathList* pathList, Point p) {
    for (int i = 0; i < pathList->length; i++) {
        if (p.x == pathList->path[i].x && p.y == pathList->path[i].y) {
            return true;
        }
    }
    return false;
}
