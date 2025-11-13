#ifndef AREA_H
#define AREA_H

#include "viewport.h"
#include <SDL2/SDL_render.h>
#define BIT_SET(mask, index) ((mask)[(index) >> 6] |= (1ULL << ((index) & 63)))
#define BIT_CLR(mask, index) ((mask)[(index) >> 6] &= ~(1ULL << ((index) & 63)))
#define BIT_TST(mask, index) (((mask)[(index) >> 6] >> ((index) & 63)) & 1ULL)

typedef struct {
  int x, y;
  char c;
} GridCell;

typedef struct {
  int w, h;
  int wall_count, comment_count;
  GridCell *wall, *comment;
  unsigned long long *mask;
} Grid;

typedef struct {
  int w, h;
  int grid_x, grid_y;
  Grid *grid;
} Area;

Area *area_init(char *file_path);

void area_render(SDL_Renderer *ren, Viewport vp, Area *area, int cell_w,
                 int cell_h);

int is_colliding(Area *area, int x, int y);

void area_destroy(Area *area);

#endif
