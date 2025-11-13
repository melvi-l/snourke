#include "viewport.h"

int is_inside(Viewport vp, int x, int y) {
  return ((x >= (int)vp.x) & (x < (int)(vp.x + .5) + vp.w) & (y >= (int)vp.y) &
          (y < (int)(vp.y + .5) + vp.h));
}
