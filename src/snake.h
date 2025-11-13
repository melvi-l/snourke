#ifndef SNAKE_H
#define SNAKE_H

#include "area.h"
#include "type.h"
#include "viewport.h"

typedef struct {
  int tail, head, capacity;
  int dir;
  int speed;
  Vec2 *buf;
} Snake;

Snake *snake_init(int init_size, int init_dir, double init_speed, int capacity);

void snake_set_position(Snake *s, Vec2 pos);
void snake_set_dir(Snake *s, int dir);
void snake_grow(Snake *s, int grow_count);

void snake_update(Snake *s, Vec2 *pos);
void snake_render(SDL_Renderer *ren, Viewport vp, Snake *s, int cell_w,
                  int cell_h);
void snake_destroy(Snake *s);

#endif
