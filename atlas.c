#include "atlas.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>

#define FONT_PATH "geist.ttf"
#define FONT_SIZE 64
#define CHAR_START 32
#define CHAR_END 126
#define ATLAS_COLS 10

static FontAtlas atlas;
static int is_atlas_ready = 0;
int atlas_w = ATLAS_COLS * FONT_SIZE,
    atlas_h = ((CHAR_END - CHAR_START + ATLAS_COLS) / ATLAS_COLS) * FONT_SIZE;

FontAtlas *atlas_init(SDL_Renderer *renderer, const char *fontPath,
                      int cellSize) {
  TTF_Init();
  TTF_Font *font = TTF_OpenFont(FONT_PATH, cellSize);
  if (!font) {
    fprintf(stderr, "TTF_OpenFont Error: %s\n", TTF_GetError());
    return NULL;
  }

  int charCount = CHAR_END - CHAR_START + 1;

  int cols = ATLAS_COLS;
  int rows = (charCount + cols - 1) / cols;

  atlas_w = cols * cellSize;
  atlas_h = rows * cellSize;

  SDL_Surface *atlas_surf = SDL_CreateRGBSurfaceWithFormat(
      0, cols * cellSize, rows * cellSize, 32, SDL_PIXELFORMAT_RGBA32);
  SDL_FillRect(atlas_surf, NULL, SDL_MapRGBA(atlas_surf->format, 0, 0, 0, 0));

  SDL_Color white = {255, 255, 255, 255};
  int x = 0, y = 0, i = 0;
  for (int c = CHAR_START; c <= CHAR_END; c++) {
    SDL_Surface *glyph = TTF_RenderGlyph32_Blended(font, c, white);
    if (!glyph)
      continue;

    SDL_Rect dst = {x + (cellSize - glyph->w) / 2,
                    y + (cellSize - glyph->h) / 2, glyph->w, glyph->h}; // maybe correct with a padding or something, maybe delay the centering logic to the snake
    SDL_BlitSurface(glyph, NULL, atlas_surf, &dst);
    SDL_Rect glyphRect = {x, y, cellSize, cellSize};
    atlas.glyphs[c] = glyphRect;

    SDL_FreeSurface(glyph);

    x += cellSize;
    i++;
    if (i % cols == 0) {
      x = 0;
      y += cellSize;
    }
  }

  atlas.texture = SDL_CreateTextureFromSurface(renderer, atlas_surf);
  SDL_FreeSurface(atlas_surf);

  TTF_CloseFont(font);
  is_atlas_ready = 1;

  return &atlas;
}

void atlas_destroy(void) {
  if (!is_atlas_ready)
    return;
  SDL_DestroyTexture(atlas.texture);
  TTF_Quit();
  is_atlas_ready = 0;
}

int main(int argc, char *argv[]) {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
    return 1;
  }

  if (TTF_Init() != 0) {
    fprintf(stderr, "TTF_Init Error: %s\n", TTF_GetError());
    SDL_Quit();
    return 1;
  }

  char hello_world[] = "FontAtlas *atlas_init(SDL_Renderer *renderer, const char *fontPath,";
  int len = (int)sizeof(hello_world);

  SDL_Window *win = SDL_CreateWindow(
      "Font Atlas Generator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      FONT_SIZE * (len - 1), FONT_SIZE, 0);

  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);

  SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
  SDL_RenderClear(ren);

  FontAtlas *_atlas = atlas_init(ren, "gleist.ttf", FONT_SIZE);

  int running = 1;
  SDL_Event e;
  while (running) {
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        running = 0;
    }

    SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
    SDL_RenderClear(ren);

    for (int i = 0; i < len; i++) {

      SDL_Rect src = atlas.glyphs[hello_world[i]];
      SDL_Rect dst = {FONT_SIZE * i, 0, FONT_SIZE, FONT_SIZE};

      SDL_RenderCopy(ren, atlas.texture, &src, &dst);
    }

    SDL_RenderPresent(ren);
  }

  atlas_destroy();

  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();

  return 0;
}
