#ifndef GAME_H
#define GAME_H

#include "area.h"
#include "snake.h"
#include "viewport.h"

typedef struct {
  Snake *snake;
  Area *area;
  Viewport vp;
  SDL_Renderer *ren;
  SDL_Window *win;
} State;

void game_init(State *g);
void game_loop(State *g);
void game_destroy(State *g);

#endif
