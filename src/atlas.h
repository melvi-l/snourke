#ifndef ATLAS_H
#define ATLAS_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

typedef struct {
  SDL_Texture *texture;
  SDL_Rect glyphs[128];
  int glyphW, glyphH;
} FontAtlas;

FontAtlas *atlas_init(SDL_Renderer *ren, const char *font_path, int font_size,
                      int cell_w, int cell_h);

void atlas_draw_char(char c, SDL_Renderer *ren, int x, int y, int cell_w,
                     int cell_h);

void atlas_set_color(int r, int g, int b);

void atlas_destroy(void);

#endif
