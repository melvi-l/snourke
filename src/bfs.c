#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BIT_TST(mask, index) (((mask)[(index) >> 6] >> ((index) & 63)) & 1ULL)

typedef struct {
  int x, y;
} Vec2;
typedef struct {
  int start, end;
  int size, capacity;
  int *data;
} Queue;

Queue init_queue(int data[], int capacity) {
  memset(data, 0, capacity);
  Queue q = {0, -1, 0, capacity, data};
  return q;
}
int is_empty(Queue *q) { return q->size == 0; }
int is_full(Queue *q) { return q->size == q->capacity; }
void enqueue(Queue *q, int e) {
  if (is_full(q))
    return;
  q->end = (q->end + 1) % q->capacity;
  q->size++;
  q->data[q->end] = e;
}
int dequeue(Queue *q) {
  if (is_empty(q))
    return -1;
  int e = q->data[q->start];
  q->start = (q->start + 1) % q->capacity;
  q->size--;
  return e;
}

int bfs(Vec2 src, Vec2 dst, unsigned long long grid_mask[], int g_offset_x,
        int g_offset_y, int w, int h) {
  int _data[w * h];
  Queue to_visit = init_queue(_data, w * h);
  int visited[w * h];
  memset(visited, 0, w * h);

  printf("starting bfs\n");

  enqueue(&to_visit, src.y * w + src.x);

  while (!is_empty(&to_visit)) {
    int p = dequeue(&to_visit);
    // printf("current compound index %i\n", p);
    if (visited[p] == 1)
      continue;

    int y = p / w;
    int x = p - y * w;
    // printf("visiting x:%i, y:%i\n", x, y);
    if (x == dst.x && y == dst.y) {
      // printf("found destination %i, %i\n", x, y);
      return 1;
    }

    if (x + 1 < w &&
        BIT_TST(grid_mask, (y + g_offset_y) * w + x + g_offset_x + 1) == 0)
      enqueue(&to_visit, y * w + x + 1);
    if (x - 1 >= 0 &&
        BIT_TST(grid_mask, (y + g_offset_y) * w + x + g_offset_x + 1) == 0)
      enqueue(&to_visit, y * w + x - 1);
    if (y + 1 < h &&
        BIT_TST(grid_mask, (y + g_offset_y + 1) * w + x + g_offset_x) == 0)
      enqueue(&to_visit, (y + 1) * w + x);
    if (y - 1 >= 0 &&
        BIT_TST(grid_mask, (y + g_offset_y - 1) * w + x + g_offset_x) == 0)
      enqueue(&to_visit, (y - 1) * w + x);

    visited[p] = 1;
  }

  printf("did not found dest");
  return 0;
}
