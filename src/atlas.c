#include "atlas.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>

#define FONT_PATH "geist.ttf"
#define FONT_SIZE 64
#define CELL_W 100
#define CELL_H 64
#define CHAR_START 32
#define CHAR_END 126
#define ATLAS_COLS 10

static FontAtlas atlas;
static int is_atlas_ready = 0;
int atlas_w = ATLAS_COLS * 38,
    atlas_h = ((CHAR_END - CHAR_START + ATLAS_COLS) / ATLAS_COLS) * 84;

FontAtlas *atlas_init(SDL_Renderer *ren, const char *font_path, int font_size,
                      int cell_w, int cell_h) {
  TTF_Init();
  TTF_Font *font = TTF_OpenFont(FONT_PATH, font_size);
  if (!font) {
    fprintf(stderr, "TTF_OpenFont Error: %s\n", TTF_GetError());
    return NULL;
  }

  int char_count = CHAR_END - CHAR_START + 1;

  int cols = ATLAS_COLS;
  int rows = (char_count + cols - 1) / cols;

  int w, h;
  TTF_SizeText(font, " ", &w, &h);
  atlas_w = cols * w;
  atlas_h = rows * h;

  SDL_Surface *atlas_surf = SDL_CreateRGBSurfaceWithFormat(
      0, atlas_w, atlas_h, 32, SDL_PIXELFORMAT_RGBA32);
  SDL_FillRect(atlas_surf, NULL, SDL_MapRGBA(atlas_surf->format, 0, 0, 0, 0));

  SDL_Color white = {255, 255, 255, 255};
  int x = 0, y = 0, i = 0;
  for (int c = CHAR_START; c <= CHAR_END; c++) {
    SDL_Surface *glyph = TTF_RenderGlyph32_Blended(font, c, white);
    if (!glyph)
      continue;

    SDL_Rect surf_rect = {0, 0, glyph->w, glyph->h};
    SDL_Rect atlas_rect = {x, y, 0, 0}; // w, h ignored
    SDL_BlitSurface(glyph, &surf_rect, atlas_surf, &atlas_rect);

    atlas.glyphs[c] = atlas_rect;

    x += atlas_rect.w;
    i++;
    if (i % cols == 0) {
      x = 0;
      y += atlas_rect.h;
    }

    SDL_FreeSurface(glyph);
  }

  atlas.texture = SDL_CreateTextureFromSurface(ren, atlas_surf);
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

void atlas_set_color(int r, int g, int b) {
  SDL_SetTextureColorMod(atlas.texture, r, g, b);
}

void atlas_draw_char(char c, SDL_Renderer *ren, int x, int y, int cell_w,
                     int cell_h) {
  SDL_Rect glyph_rect = atlas.glyphs[c];
  SDL_Rect dst = {x + (cell_w - glyph_rect.w) / 2,
                  y + (cell_h - glyph_rect.h) / 2, glyph_rect.w, glyph_rect.h};

  SDL_RenderCopy(ren, atlas.texture, &glyph_rect, &dst);
}

int show_atlas = 0;
int _main(int argc, char *argv[]) {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
    return 1;
  }

  if (TTF_Init() != 0) {
    fprintf(stderr, "TTF_Init Error: %s\n", TTF_GetError());
    SDL_Quit();
    return 1;
  }

  char hello_world[] = "Hello, World !";
  int len = (int)sizeof(hello_world);
  SDL_Window *win;
  if (show_atlas) {
    win = SDL_CreateWindow("Font Atlas Generator", SDL_WINDOWPOS_CENTERED,
                           SDL_WINDOWPOS_CENTERED, atlas_w, atlas_h, 0);
  } else {
    win =
        SDL_CreateWindow("Font Atlas Generator", SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED, CELL_W * (len - 1), CELL_H, 0);
  }

  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);

  SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
  SDL_RenderClear(ren);

  FontAtlas *_atlas = atlas_init(ren, "gleist.ttf", FONT_SIZE, CELL_W, CELL_H);

  SDL_Rect dst = {0, 0, atlas_w, atlas_h};

  int running = 1;
  SDL_Event e;
  while (running) {
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        running = 0;
    }

    SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
    SDL_RenderClear(ren);

    if (show_atlas) {
      SDL_RenderCopy(ren, atlas.texture, NULL, &dst);
    } else {
      for (int i = 0; i < len; i++) {
        atlas_draw_char(hello_world[i], ren, i * CELL_W, 0, CELL_W, CELL_H);
      }
    }

    SDL_RenderPresent(ren);
  }

  atlas_destroy();

  TTF_Quit();
  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();

  return 0;
}
