#include "atlas.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>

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
  if (is_atlas_ready) {
    fprintf(stderr, "atlas already initialized\n");
    return &atlas;
  }

  TTF_Init();
  TTF_Font *font = TTF_OpenFont(font_path, font_size);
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
