#include "atlas.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_timer.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

// global const
#define CELL_X 12
#define CELL_Y 24
#define MARGIN_X 4
#define MARGIN_Y 4

#define MAX_VP_W 52
#define MAX_VP_H 52
#define VP_PAD_X 16
#define VP_PAD_Y 16

#define FRAME 16
#define NORMAL_SPEED 8 * FRAME
#define DASH_SPEED 4 * FRAME

#define SNAKE_INIT_SIZE 5
#define SNAKE_INIT_POS (Vec2){69, 18}
#define APPLE_INIT_SIZE (Vec2){69, 18}

#define IQ_MAXSIZE 2

// op macro
#define BIT_SET(mask, index) ((mask)[(index) >> 6] |= (1ULL << ((index) & 63)))
#define BIT_CLR(mask, index) ((mask)[(index) >> 6] &= ~(1ULL << ((index) & 63)))
#define BIT_TST(mask, index) (((mask)[(index) >> 6] >> ((index) & 63)) & 1ULL)

#define CIRCULAR_ADD(a, b) a = (a + b + grid_w * grid_h) % (grid_w * grid_h)

#define INSIDE_VP(_x, _y)                                                      \
  (_x >= vpPos.x) & (_x < vpPos.x + vpDim.x) & (_y >= vpPos.y) &               \
      (_y < vpPos.y + vpDim.y)

// type def
typedef struct {
  int data[IQ_MAXSIZE];
  int start, end;
  int size;
} Queue;

typedef struct {
  int x, y;
} Vec2;

typedef struct {
  int x, y;
  char c;
} GridCell;

enum Direction { UP, DOWN, LEFT, RIGHT };

int main(int argc, char *argv[]) {
  srand(time(NULL));

  // ==== SOURCE PARSING ====
  FILE *f = fopen("src/main.c", "r");
  if (!f) {
    return 1;
  }

  int col_count = 0;
  int row_count = 0;
  int col = 0;

  int wall_count = 0;
  int comment_count = 0;
  int is_comment = 0;

  char c;
  char prev = 0;
  while ((c = fgetc(f)) != EOF) {
    if (c == '\n') {
      (row_count)++;
      if (col > col_count)
        col_count = col;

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
    (row_count)++;
    if (col > col_count)
      col_count = col;
  }
  printf("wall - %i ; comment - %i\n", wall_count, comment_count);
  printf("total %i", wall_count + comment_count);

  rewind(f);

  // init grid
  int grid_w = col_count + 2 * MARGIN_X;
  int grid_h = row_count + 2 * MARGIN_Y;
  printf("gridW %i, gridH %i\n", grid_w, grid_h);
  GridCell grid_wall[wall_count];
  GridCell grid_comment[comment_count];
  uint64_t grid_mask[(grid_w * grid_h + 63) / 64];
  memset(grid_mask, 0, sizeof(grid_mask));

  int y = MARGIN_Y, x = MARGIN_X;

  int wall_i = 0, comment_i = 0;
  is_comment = 0;

  c = 0;
  prev = 0;
  while ((c = fgetc(f)) != EOF) {
    if (c == '\n') {
      y++;
      x = MARGIN_X;
      prev = 0;
      is_comment = 0;
      continue;
    }
    // printf("for is_comment=%i, wall=%i, comment=%i, prev=%c\n", is_comment,
    // wall_i, comment_i, prev);
    // printf("%i,", wall_i);
    //

    if (c == '/' && prev == '/' && !is_comment) {
      is_comment = 1;

      GridCell gc = grid_wall[wall_i - 1];
      grid_comment[comment_i++] = grid_wall[--wall_i];
      gc = grid_comment[comment_i - 1];
      BIT_CLR(grid_mask, y * grid_w + x - 1);
    }

    GridCell gc = {x, y, c};
    if (is_comment) {
      printf("i %i, XY %i, %i\n", comment_i, gc.x, gc.y);
      grid_comment[comment_i++] = gc;
    } else {
      // printf("w %i,", wall_i);
      grid_wall[wall_i++] = gc;
      if (c != ' ') {
        BIT_SET(grid_mask, y * grid_w + x);
      }
    }

    x++;
    prev = c;
  }

  fclose(f);

  // ==== INIT ====
  // init queue
  int dir = DOWN;
  Queue iq;
  iq.start = 0;
  iq.end = -1;
  iq.size = 0;

  // init viewport
  Vec2 vpDim = {MAX_VP_W, MAX_VP_H};
  if (vpDim.y > grid_w)
    vpDim.x = grid_w;
  if (vpDim.y > grid_h)
    vpDim.y = grid_h;
  printf("vp width %i, vp height %i\n", vpDim.x, vpDim.y);
  Vec2 vpPos;
  vpPos.x = SNAKE_INIT_POS.x - vpDim.x / 2;
  if (vpPos.x < 0)
    vpPos.x = 0;
  if (vpPos.x + vpDim.x > grid_w)
    vpPos.x = grid_w - vpDim.x;
  vpPos.y = SNAKE_INIT_POS.y - vpDim.y / 2;
  if (vpPos.y < 0)
    vpPos.y = 0;
  if (vpPos.y + vpDim.y > grid_h)
    vpPos.y = grid_h - vpDim.y;
  printf("init vp %i,%i\n", vpPos.x, vpPos.y);

  // init snake
  int tail = 0; // excl
  int head = SNAKE_INIT_SIZE;
  Vec2 snake[grid_w * grid_h];
  Vec2 pos = SNAKE_INIT_POS;
  for (int i = head; i != tail; i--) {
    snake[i] = pos;
    pos.y -= 1;
  }

  // init apple
  Vec2 apple = APPLE_INIT_SIZE;

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
    return 1;
  }

  SDL_Window *win = SDL_CreateWindow("SDL Checkerboard", SDL_WINDOWPOS_CENTERED,
                                     SDL_WINDOWPOS_CENTERED, vpDim.x * CELL_X,
                                     vpDim.y * CELL_Y, 0);

  if (!win) {
    fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
    SDL_Quit();
    return 2;
  }

  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
  if (!ren) {
    fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 3;
  }

  atlas_init(ren, "geist.ttf", CELL_Y, CELL_X, CELL_Y);

  // ==== GAME LOOP ====
  int is_running = 1;
  int is_dashing = 0;
  SDL_Event e;
  Vec2 vpTarget = vpPos;

  uint64_t last_time = SDL_GetPerformanceCounter(), current_time,
           freq = SDL_GetPerformanceFrequency();
  double physic_delta_time = 0, delta_time, delay;
  while (is_running) {
    current_time = SDL_GetPerformanceCounter();
    delta_time = (double)(current_time - last_time) * 1000. / freq;
    physic_delta_time += delta_time;
    last_time = current_time;

    // event -- every frame
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        is_running = 0;

      if (e.type == SDL_KEYDOWN) {

        int last;
        if (iq.end >= 0) {
          last = iq.data[iq.end];
        } else {
          last = -1;
        }

        int d = -1;
        switch (e.key.keysym.sym) {
        // add move buffer and disable illegal move
        case SDLK_UP:
          if (last == DOWN)
            break;
          d = UP;
          break;
        case SDLK_DOWN:
          if (last == UP)
            break;
          d = DOWN;
          break;
        case SDLK_LEFT:
          if (last == RIGHT)
            break;
          d = LEFT;
          break;
        case SDLK_RIGHT:
          if (last == LEFT)
            break;
          d = RIGHT;
          break;

        case SDLK_RETURN:
        case SDLK_SPACE:
          if (!is_dashing) {
            printf("dash\n");
            is_dashing = 1;
          }
          break;
        }

        if (d != -1 && iq.size != IQ_MAXSIZE) {
          iq.end = (iq.end + 1) % IQ_MAXSIZE;
          iq.data[iq.end] = d;
          iq.size++;
        }
      }

      if (e.type == SDL_KEYUP) {
        switch (e.key.keysym.sym) {
        case SDLK_RETURN:
        case SDLK_SPACE:
          printf("undash\n");
          is_dashing = 0;
          break;
        }
      }
    }

    // game loop - every 8 or 4 frame
    if (physic_delta_time > (is_dashing ? DASH_SPEED : NORMAL_SPEED)) {
      printf("physic%f\n", physic_delta_time);
      if (iq.size != 0) {
        dir = iq.data[iq.start];
        iq.start = (iq.start + 1) % IQ_MAXSIZE;
        iq.size--;
      }

      pos = snake[head];
      switch (dir) {
      case UP:
        pos.y--;
        break;
      case DOWN:
        pos.y++;
        break;
      case LEFT:
        pos.x--;
        break;
      case RIGHT:
        pos.x++;
        break;
      }

      if (pos.x < 0 || pos.x >= grid_w || pos.y < 0 || pos.y >= grid_h ||
          BIT_TST(grid_mask, pos.y * grid_w + pos.x)) {
        is_running = 0;
        break;
      }

      CIRCULAR_ADD(head, 1);
      snake[head] = pos;

      if (pos.x == apple.x && pos.y == apple.y) {
        do {
          apple.x = rand() % grid_w;
          apple.y = rand() % grid_h;
        } while (apple.x < vpPos.x || apple.x > vpPos.x + vpDim.x ||
                 apple.y < vpPos.x || apple.y > vpPos.y + vpDim.y ||
                 !BIT_TST(grid_mask, apple.y * grid_w + apple.x));
      } else {
        CIRCULAR_ADD(tail, 1);
      }

      // viewport shifting
      if (pos.x < vpTarget.x + VP_PAD_X && vpTarget.x > 0)
        vpTarget.x--;
      if (pos.x > vpTarget.x + vpDim.x - VP_PAD_X &&
          vpTarget.x + vpDim.x < grid_w)
        vpTarget.x++;
      if (pos.y < vpTarget.y + VP_PAD_Y && vpTarget.y > 0)
        vpTarget.y--;
      if (pos.y > vpTarget.y + vpDim.y - VP_PAD_Y &&
          vpTarget.y + vpDim.y < grid_h)
        vpTarget.y++;

      physic_delta_time -= is_dashing ? DASH_SPEED : NORMAL_SPEED;
    }

    // update vp
    vpPos = vpTarget;

    SDL_SetRenderDrawColor(ren, 20, 20, 20, 255);
    SDL_RenderClear(ren);
    atlas_set_color(255, 255, 255);
    // draw bitmask -- blue
    SDL_SetRenderDrawColor(ren, 0, 0, 240, 255);
    for (int y = 0; y < vpDim.y; y++) {
      for (int x = 0; x < vpDim.x; x++) {
        if (!INSIDE_VP(x + vpPos.x, y + vpPos.y))
          continue;
        if (BIT_TST(grid_mask, (y + vpPos.y) * grid_w + (x + vpPos.x))) {
          SDL_Rect cell = {x * CELL_X, y * CELL_Y, CELL_X, CELL_Y};
          SDL_RenderFillRect(ren, &cell);
        }
      }
    }
    // draw wall -- white
    for (int i = 0; i < wall_count; i++) {
      GridCell gc = grid_wall[i];

      if (!INSIDE_VP(gc.x, gc.y))
        continue;
      atlas_draw_char(gc.c, ren, (gc.x - vpPos.x) * CELL_X,
                      (gc.y - vpPos.y) * CELL_Y, CELL_X, CELL_Y);
    }
    // draw comment -- grey
    atlas_set_color(120, 120, 120);
    for (int i = 0; i < comment_count; i++) {
      GridCell gc = grid_comment[i];
      if (!INSIDE_VP(gc.x, gc.y))
        continue;
      atlas_draw_char(gc.c, ren, (gc.x - vpPos.x) * CELL_X,
                      (gc.y - vpPos.y) * CELL_Y, CELL_X, CELL_Y);
    }

    // draw apple -- red
    if (apple.x >= vpPos.x && apple.x <= vpPos.x + vpDim.x &&
        apple.y >= vpPos.y && apple.y <= vpPos.y + vpDim.y) {
      SDL_SetRenderDrawColor(ren, 255, 50, 50, 255);
      SDL_Rect cell = {(apple.x - vpPos.x) * CELL_X,
                       (apple.y - vpPos.y) * CELL_Y, CELL_X, CELL_Y};
      SDL_RenderFillRect(ren, &cell);
    }
    // draw snake -- green
    SDL_SetRenderDrawColor(ren, 50, 200, 50, 5);
    int i = head;
    while (i != tail) {
      pos = snake[i];
      CIRCULAR_ADD(i, -1);

      if (pos.x < vpPos.x && apple.x > vpPos.x + vpDim.x && apple.y < vpPos.y &&
          pos.y > vpPos.y + vpDim.y)
        continue;
      SDL_Rect cell = {(pos.x - vpPos.x) * CELL_X, (pos.y - vpPos.y) * CELL_Y,
                       CELL_X, CELL_Y};
      SDL_RenderFillRect(ren, &cell);
    }

    SDL_RenderPresent(ren);
    // Throttle
    delay = FRAME - (SDL_GetPerformanceCounter() - current_time) * 1000. / freq;
    printf("delay %f\n", delay);
    if (delay > 0)
      SDL_Delay(delay);
  }

  atlas_destroy();
  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();

  return 0;
}
