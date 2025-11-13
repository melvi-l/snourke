#ifndef TYPES_H
#define TYPES_H

typedef struct {
  int x, y;
} Vec2;

typedef struct {
  int start, end;
  int size;
  int *data;
} Queue;

enum Direction { UP, DOWN, LEFT, RIGHT };

#endif
