#ifndef BFS_H
#define BFS_H
#include "type.h"
#include <stdint.h>

int bfs(Vec2 src, Vec2 dst, unsigned long long grid_mask[], int g_offset_x,
        int g_offset_y, int w, int h);
#endif
