#include "snake.h"

#define CIRCULAR_ADD(a, b) a = ((a + b + s->capacity) % s->capacity)

// maybe don't initialized the snake each area change
Snake *snake_init(int init_size, int init_dir, double init_speed,
                  int capacity) {
  Vec2 *buf = malloc(capacity * sizeof(Vec2));
  memset(buf, -1, sizeof(Vec2) * capacity);

  int tail = 0; // excl
  int head = init_size;

  Snake *s = malloc(sizeof(Snake));
  *s = (Snake){tail, head, capacity, init_dir, init_speed, buf};
  return s;
}

void snake_set_position(Snake *s, Vec2 pos) { s->buf[s->head] = pos; }
void snake_set_dir(Snake *s, int new_dir) {
  printf("dir to %i\n", new_dir);
  int allow = 1;
  switch (new_dir) {
  case UP:
    if (s->dir == DOWN)
      allow = 0;
    break;
  case DOWN:
    if (s->dir == UP)
      allow = 0;
    break;
  case LEFT:
    if (s->dir == RIGHT)
      allow = 0;
    break;
  case RIGHT:
    if (s->dir == LEFT)
      allow = 0;
    break;
  }
  if (allow)
    s->dir = new_dir;
}

void snake_grow(Snake *s, int grow_count) {
  CIRCULAR_ADD(s->tail, -grow_count);
}

void snake_update(Snake *s, Vec2 *pos) {
  *pos = s->buf[s->head];
  switch (s->dir) {
  case UP:
    pos->y--;
    break;
  case DOWN:
    pos->y++;
    break;
  case LEFT:
    pos->x -= 2;
    break;
  case RIGHT:
    pos->x += 2;
    break;
  }

  CIRCULAR_ADD(s->head, 1);
  s->buf[s->head] = *pos;

  CIRCULAR_ADD(s->tail, 1);

  return;
};

void snake_render(SDL_Renderer *ren, Viewport vp, Snake *s, int cell_w,
                  int cell_h) {
  SDL_SetRenderDrawColor(ren, 50, 200, 50, 255);

  Vec2 pos;
  int i = s->head;
  while (i != s->tail) {
    pos = s->buf[i];
    CIRCULAR_ADD(i, -1);

    if (pos.x < vp.x && pos.x > vp.x + vp.w && pos.y < vp.y &&
        pos.y > vp.y + vp.h)
      continue;
    SDL_Rect cell = {(pos.x - vp.x) * cell_w, (pos.y - vp.y) * cell_h, cell_w,
                     cell_h};
    SDL_RenderFillRect(ren, &cell);
  }
};
void snake_destroy(Snake *s) {
  if (!s)
    return;

  free(s->buf);
  free(s);
};
