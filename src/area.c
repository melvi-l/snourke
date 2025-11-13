#include "area.h"
#include "atlas.h"
#include "viewport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PADDING_X 5
#define PADDING_Y 1

Grid *grid_init(char *source, int source_size) {
  int w = 0;
  int h = 0;
  int col = 0;

  int wall_count = 0;
  int comment_count = 0;

  int is_comment = 0;
  char c;
  char prev = 0;
  for (int i = 0; i < source_size - 1; i++) {
    c = source[i];
    if (c == '\n') {
      (h)++;
      if (col > w)
        w = col;

      col = 0;
      prev = 0;
      is_comment = 0;
      continue;
    }
    if (c == '/' && prev == '/' && !is_comment) {
      is_comment = 1;
      wall_count--;
      comment_count++;
    }

    if (is_comment) {
      comment_count++;
    } else {
      wall_count++;
    }

    col++;
    prev = c;
  }
  if (col > 0) {
    (h)++;
    if (col > w)
      w = col;
  }
  printf("wall - %i ; comment - %i\n", wall_count, comment_count);
  printf("total %i", wall_count + comment_count);

  // init grid
  printf("gridW %i, gridH %i\n", w, h);
  GridCell *wall = malloc(sizeof(GridCell) * wall_count);
  GridCell *comment = malloc(sizeof(GridCell) * comment_count);
  int mask_size = (w * h + 63) / 64;
  unsigned long long *mask = malloc(sizeof(unsigned long long) * mask_size);
  memset(mask, 0, mask_size * sizeof(*mask));

  int y = 0, x = 0;
  int wall_i = 0, comment_i = 0;
  is_comment = 0;
  c = 0;
  prev = 0;
  for (int i = 0; i < source_size; i++) {
    c = source[i];
    if (c == '\n') {
      y++;
      x = 0;
      prev = 0;
      is_comment = 0;
      continue;
    }

    if (c == '/' && prev == '/' && !is_comment) {
      is_comment = 1;

      comment[comment_i++] = wall[--wall_i];
      BIT_CLR(mask, y * w + x - 1);
    }

    GridCell gc = {x, y, c};
    if (is_comment) {
      comment[comment_i++] = gc;
    } else {
      wall[wall_i++] = gc;
      if (c != ' ') {
        BIT_SET(mask, y * w + x);
      }
    }

    x++;
    prev = c;
  }
  Grid *grid = malloc(sizeof(*grid));
  *grid = (Grid){w, h, wall_count, comment_count, wall, comment, mask};
  return grid;
}

int grid_is_wall(Grid *grid, int x, int y) {
  if (x < 0 || x >= grid->w || y < 0 || y >= grid->h)
    return 0;
  return BIT_TST(grid->mask, y * grid->w + x);
}

void grid_render(SDL_Renderer *ren, Viewport vp, Grid *grid, int offset_x,
                 int offset_y, int cell_w, int cell_h) {
  atlas_set_color(255, 255, 255);
  // draw wall -- white
  for (int i = 0; i < grid->wall_count; i++) {
    GridCell gc = grid->wall[i];

    if (!is_inside(vp, gc.x, gc.y))
      continue;
    atlas_draw_char(gc.c, ren, (gc.x - vp.x + offset_x) * cell_w,
                    (gc.y - vp.y + offset_y) * cell_h, cell_w, cell_h);
  }
  // draw comment -- grey
  atlas_set_color(120, 120, 120);
  for (int i = 0; i < grid->comment_count; i++) {
    GridCell gc = grid->comment[i];
    if (!is_inside(vp, gc.x, gc.y))
      continue;
    atlas_draw_char(gc.c, ren, (gc.x - vp.x + offset_x) * cell_w,
                    (gc.y - vp.y + offset_y) * cell_h, cell_w, cell_h);
  }
}

void grid_destroy(Grid *grid) {
  if (!grid)
    return;

  free(grid->wall);
  free(grid->comment);
  free(grid->mask);
}

Area *area_init(char *file_path) {
  FILE *f = fopen(file_path, "r");
  if (!f) {
    fprintf(stderr, "Unable to open file\n");
    exit(1);
  }

  fseek(f, 0, SEEK_END);
  long source_size = ftell(f);
  rewind(f);

  char *source = malloc(source_size + 1);
  fread(source, 1, source_size, f);
  source[source_size] = '\0';
  fclose(f);

  Grid *grid = grid_init(source, source_size);

  Area *area = malloc(sizeof(*area));
  *area = (Area){grid->w + 4 + PADDING_X, grid->h + PADDING_Y * 2, PADDING_X,
                 PADDING_Y, grid};
  return area;
}

void area_render(SDL_Renderer *ren, Viewport vp, Area *area, int cell_w,
                 int cell_h) {
  if (!area)
    return;

  // draw inside and outline
  SDL_SetRenderDrawColor(ren, 25, 25, 25, 255);
  SDL_Rect cell = {-vp.x * cell_w, -vp.y * cell_h, area->w * cell_w,
                   area->h * cell_h};
  SDL_RenderFillRect(ren, &cell);
  SDL_SetRenderDrawColor(ren, 160, 160, 160, 255);
  SDL_RenderDrawRect(ren, &cell);

  atlas_set_color(120, 120, 120);
  for (int i = 0; i < area->grid->h; i++) {
    char buf[PADDING_X - 1];
    int len = sprintf(buf, "%d", i);
    for (int c = 0; c < len; c++) {
      atlas_draw_char(buf[c], ren, (c + PADDING_X - 1 - len - vp.x) * cell_w,
                      (i + area->grid_y - vp.y) * cell_h, cell_w, cell_h);
    }
  }

  // draw bitmask -- blue
  int x, y;
  SDL_SetRenderDrawColor(ren, 0, 50, 100, 255);
  for (int vy = 0; vy <= vp.h; vy++) { // renderer int ref
    for (int vx = 0; vx <= vp.w; vx++) {
      x = vx + (int)vp.x; // world ref
      y = vy + (int)vp.y;
      if (!is_colliding(area, x, y))
        continue;
      SDL_Rect cell = {(vx + (int)vp.x - vp.x) * cell_w, // renderer ref
                       (vy + (int)vp.y - vp.y) * cell_h, cell_w, cell_h};
      SDL_RenderFillRect(ren, &cell);
    }
  }

  // draw grid
  grid_render(ren, vp, area->grid, area->grid_x, area->grid_y, cell_w, cell_h);
}

int is_colliding(Area *area, int x, int y) {
  return x < 0 || x >= area->w || y < 0 || y >= area->h ||
         grid_is_wall(area->grid, x - area->grid_x, y - area->grid_y);
}

void area_destroy(Area *area) {
  if (!area)
    return;

  grid_destroy(area->grid);
  free(area);
}
