#ifndef VIEWPORT_H
#define VIEWPORT_H

typedef struct {
  double x, y;
  int w, h;
} Viewport;

int is_inside(Viewport vp, int x, int y); // NOTE: maybe use Vec2

#endif
