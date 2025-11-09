#include "atlas.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>

#define FONT_PATH "geist.ttf"
#define FONT_SIZE 64
#define CELL_W (FONT_SIZE / 2)
#define CELL_H FONT_SIZE
#define CHAR_START 32
#define CHAR_END 126
#define ATLAS_COLS 10

static FontAtlas atlas;
static int is_atlas_ready = 0;
int atlas_w = ATLAS_COLS * FONT_SIZE,
    atlas_h = ((CHAR_END - CHAR_START + ATLAS_COLS) / ATLAS_COLS) * FONT_SIZE;

FontAtlas *atlas_init(SDL_Renderer *renderer, const char *font_path,
                      int font_size) {
  TTF_Init();
  TTF_Font *font = TTF_OpenFont(FONT_PATH, font_size);
  if (!font) {
    fprintf(stderr, "TTF_OpenFont Error: %s\n", TTF_GetError());
    return NULL;
  }

  int char_count = CHAR_END - CHAR_START + 1;

  int max_w = 0, max_h = 0;
  for (int c = CHAR_START; c <= CHAR_END; c++) {
    int minx, maxx, miny, maxy, advance;
    if (TTF_GlyphMetrics32(font, c, &minx, &maxx, &miny, &maxy, &advance) ==
        0) {
      SDL_Rect metrics = {minx, miny, maxx - minx, maxy - miny};
      atlas.glyphs[c] = metrics;
      int w = maxx - minx;
      int h = maxy - miny;
      if (w > max_w)
        max_w = w;
      if (h > max_h)
        max_h = h;
    }
  }
  printf("max %i, %i\n", max_w, max_h);

  int cols = ATLAS_COLS;
  int rows = (char_count + cols - 1) / cols;

  atlas_w = cols * max_w;
  atlas_h = rows * max_h;

  SDL_Surface *atlas_surf = SDL_CreateRGBSurfaceWithFormat(
      0, atlas_w, atlas_h, 32, SDL_PIXELFORMAT_RGBA32);
  SDL_FillRect(atlas_surf, NULL, SDL_MapRGBA(atlas_surf->format, 0, 0, 0, 0));

  SDL_Color white = {255, 255, 255, 255};
  int x = 0, y = 0, i = 0;
  for (int c = CHAR_START; c <= CHAR_END; c++) {
    SDL_Surface *glyph = TTF_RenderGlyph32_Blended(font, c, white);
    if (!glyph)
      continue;

    // printf("glyph dim %i,%i\n", glyph->w, glyph->h);
    SDL_Rect metrics = atlas.glyphs[c];
    printf("%i,%i,%i,%i\n", metrics.x, metrics.y, metrics.w, metrics.h);
    SDL_Rect glyphRect = {x, y, 0, 0}; // w, h ignored
    SDL_BlitSurface(glyph, &metrics, atlas_surf, &glyphRect);
    atlas.glyphs[c] = glyphRect;

    SDL_FreeSurface(glyph);

    x += metrics.w;
    i++;
    if (i % cols == 0) {
      x = 0;
      y += max_h;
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

  char hello_world[] = "Hello, World !";
  int len = (int)sizeof(hello_world);

  //  SDL_Window *win =
  //      SDL_CreateWindow("Font Atlas Generator", SDL_WINDOWPOS_CENTERED,
  //                       SDL_WINDOWPOS_CENTERED, CELL_W * (len - 1), CELL_H,
  //                       0);

  SDL_Window *win =
      SDL_CreateWindow("Font Atlas Generator", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, atlas_w, atlas_h, 0);

  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);

  SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
  SDL_RenderClear(ren);

  FontAtlas *_atlas = atlas_init(ren, "gleist.ttf", FONT_SIZE);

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

    // for (int i = 0; i < len; i++) {

    //   SDL_Rect src = atlas.glyphs[hello_world[i]];
    //   SDL_Rect dst = {CELL_W * i + (CELL_W - src.w) / 2, (CELL_H - src.h) /
    //   2,
    //                   CELL_W, CELL_H};

    //   SDL_RenderCopy(ren, atlas.texture, &src, &dst);
    // }

    SDL_RenderCopy(ren, atlas.texture, NULL, &dst);

    SDL_RenderPresent(ren);
  }

  atlas_destroy();

  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();

  return 0;
}
