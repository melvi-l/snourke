#include "game.h"
#include "area.h"
#include "atlas.h"
#include "bfs.h"
#include "snake.h"
#include "type.h"
#include "viewport.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_timer.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

// global const
#define FONT_PATH "assets/geist.ttf"
#define CELL_X 12
#define CELL_Y 24
#define MARGIN_X 4
#define MARGIN_Y 4

#define MAX_VP_W 108
#define MAX_VP_H 40
#define VP_PAD_X 16
#define VP_PAD_Y 16

#define FRAME 16
#define NORMAL_SPEED 8 * FRAME
#define DASH_SPEED 4 * FRAME

#define SNAKE_INIT_SIZE 5
#define SNAKE_INIT_POS (Vec2){69, 18}
#define APPLE_INIT_SIZE (Vec2){69, 18}

#define IQ_MAXSIZE 2

#define CIRCULAR_ADD(a, b)                                                     \
  a = ((a + b + area->w * area->h) % (area->w * area->h))

int data[IQ_MAXSIZE];
static Queue iq = {.start = 0, .end = -1, .size = 0, .data = data};
Vec2 apple;

void game_init(State *g) {
  printf("game init");
  srand(time(NULL));

  Area *area = area_init("src/game.c");

  // init viewport
  Viewport vp = {0, 0, MAX_VP_W, MAX_VP_H};
  vp.x = SNAKE_INIT_POS.x - vp.w / 2;
  if (vp.x < 0 || vp.x + vp.w > area->w)
    vp.x = (area->w - MAX_VP_W) / 2;
  printf("vp.x %f\n", vp.x);
  vp.y = SNAKE_INIT_POS.y - vp.h / 2;
  if (vp.y < 0)
    vp.y = 0;
  if (vp.y + vp.h > area->h)
    vp.y = area->h - vp.h;

  // init snake
  Snake *snake = snake_init(SNAKE_INIT_SIZE, DOWN, 1., area->w * area->h);

  snake_set_position(snake, SNAKE_INIT_POS);

  // init apple
  apple = APPLE_INIT_SIZE;

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
    return;
  }

  SDL_Window *win = SDL_CreateWindow("SDL Checkerboard", SDL_WINDOWPOS_CENTERED,
                                     SDL_WINDOWPOS_CENTERED, MAX_VP_W * CELL_X,
                                     MAX_VP_H * CELL_Y, 0);

  if (!win) {
    fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
    SDL_Quit();
    return;
  }

  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
  if (!ren) {
    fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
    SDL_DestroyWindow(win);
    SDL_Quit();
    return;
  }

  atlas_init(ren, FONT_PATH, CELL_Y, CELL_X, CELL_Y);

  g->snake = snake;
  g->vp = vp;
  g->area = area;
  g->win = win;
  g->ren = ren;
}

void game_loop(State *g) {
  int is_running = 1;
  int is_dashing = 0;
  SDL_Event e;
  Vec2 vpTarget = {g->vp.x, g->vp.y};

  unsigned long long last_time = SDL_GetPerformanceCounter(), current_time,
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

      int dir;
      if (e.type == SDL_KEYDOWN) {

        // int last;
        // if (iq.end >= 0) {
        //   last = iq.data[iq.end];
        // } else {
        //   last = -1;
        // }

        switch (e.key.keysym.sym) {
        // add move buffer and disable illegal move
        case SDLK_UP:
          dir = UP;
          break;
        case SDLK_DOWN:
          dir = DOWN;
          break;
        case SDLK_LEFT:
          dir = LEFT;
          break;
        case SDLK_RIGHT:
          dir = RIGHT;
          break;

        case SDLK_RETURN:
        case SDLK_SPACE:
          if (!is_dashing) {
            printf("dash\n");
            is_dashing = 1;
          }
          break;
        }

        printf("end %i\n", iq.end);
        iq.end = (iq.end + 1) % IQ_MAXSIZE;
        printf("end %i\n", iq.end);
        iq.data[iq.end] = dir;
        iq.size++;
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
      if (iq.size != 0) {
        int dir = iq.data[iq.start];
        iq.start = (iq.start + 1) % IQ_MAXSIZE;
        iq.size--;

        snake_set_dir(g->snake, dir);
      }

      Vec2 pos;
      snake_update(g->snake, &pos);

      if (is_colliding(g->area, pos.x, pos.y)) {
        printf("%i, %i is colliding\n", pos.x, pos.y);
        is_running = 0;
        break;
      }

      if (pos.x == apple.x && pos.y == apple.y) {
        do {
          apple.x = g->vp.x + rand() % g->vp.w;
          apple.y = g->vp.y + rand() % g->vp.h;
        } while (is_colliding(g->area, apple.x, apple.y) &&
                 bfs(pos, apple, g->area->grid->mask, g->vp.x, g->vp.y, g->vp.w,
                     g->vp.h));
        snake_grow(g->snake, 1);
      }
      // viewport shifting
      if (pos.x < vpTarget.x + VP_PAD_X && vpTarget.x > 0)
        vpTarget.x--;
      if (pos.x > vpTarget.x + g->vp.w - VP_PAD_X &&
          vpTarget.x + g->vp.w < g->area->w)
        vpTarget.x++;
      if (pos.y < vpTarget.y + VP_PAD_Y && vpTarget.y > 0)
        vpTarget.y--;
      if (pos.y > vpTarget.y + g->vp.h - VP_PAD_Y &&
          vpTarget.y + g->vp.h < g->area->h)
        vpTarget.y++;

      physic_delta_time -= is_dashing ? DASH_SPEED : NORMAL_SPEED;
    }

    // update vp
    g->vp.x += (vpTarget.x - g->vp.x) * (1 / delta_time);
    g->vp.y += (vpTarget.y - g->vp.y) * (1 / delta_time);

    SDL_SetRenderDrawColor(g->ren, 20, 20, 20, 255);
    SDL_RenderClear(g->ren);
    area_render(g->ren, g->vp, g->area, CELL_X, CELL_Y);
    // draw apple -- red
    if (apple.x >= g->vp.x && apple.x <= g->vp.x + g->vp.w &&
        apple.y >= g->vp.y && apple.y <= g->vp.y + g->vp.h) {
      SDL_SetRenderDrawColor(g->ren, 255, 50, 50, 255);
      SDL_Rect cell = {(apple.x - g->vp.x) * CELL_X,
                       (apple.y - g->vp.y) * CELL_Y, CELL_X, CELL_Y};
      SDL_RenderFillRect(g->ren, &cell);
    }
    // draw snake -- green
    snake_render(g->ren, g->vp, g->snake, CELL_X, CELL_Y);

    SDL_RenderPresent(g->ren);
    // Throttle
    delay = FRAME - (SDL_GetPerformanceCounter() - current_time) * 1000. / freq;
    if (delay > 0)
      SDL_Delay(delay);
  }
}

void game_destroy(State *g) {
  snake_destroy(g->snake);
  area_destroy(g->area);
  atlas_destroy();
  SDL_DestroyRenderer(g->ren);
  SDL_DestroyWindow(g->win);
  SDL_Quit();

  printf("==== GAME OVER ====\n");
}
