#pragma once

#include "dungeon.h"
#include "types.hpp"

#include <cstdio>
#include <vector>

// EntityData for pathfinding
struct EntityData {
    Entity entities[32];
    int entity_counter;
};

//
// max tile distance
//
#define MAX_NODES 32

#define DEF_MAX 999

typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    Point parent;
    Point current;
    int g;
    int h;
    int f;
} Node;

typedef struct {
    //Point path[MAX_NODES];
    Point* path;
    int length;
    bool unreachable;
} PathList;

//extern void aStarSearch(MapData* map, Point src, Point dest, PathList* pathList, bool cut_corners);
// extern void dijkstra(MapData* map, Point src, Point dest, PathList* pathList);
// extern void aStarSearch(MapData* map, Point src, Point dest, PathList* pathList);
//extern void aStarSearch(MapData* map, Point src, Point dest, PathList* pathList, bool cut_corners);
//void aStarSearch(MapData* map, Point src, Point dest, PathList* pathList, bool cut_corners, bool ents_block, Entity* ignore);


void astar_around_ents(MapData* map, EntityData* entity_data, PathList* path_list, Point src, Point dest, Entity* src_ent, bool cut_world_corners);
void astar_through_ents(MapData* map, PathList* pathList, Point src, Point dest, bool cut_world_corners);

void freePathList(PathList* pathList);
bool isInPathList(PathList* pathList, Point p);
