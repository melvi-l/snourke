#ifndef ATLAS_H
#define ATLAS_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

typedef struct {
  SDL_Texture *texture;
  SDL_Rect glyphs[128]; 
  int glyphW, glyphH;
} FontAtlas;

FontAtlas *atlas_init(SDL_Renderer *renderer, const char *fontPath, int fontSize);

void atlas_destroy(void);

#endif
