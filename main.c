#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_render.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define CELL_SIZE 8
#define MARGIN_X 8
#define MARGIN_Y 8

#define MAX_VP_W 64
#define MAX_VP_H 64
#define VP_PAD_X 16
#define VP_PAD_Y 16

#define SNAKE_INIT_SIZE 5
#define SNAKE_INIT_POS ((Vec2){69, 18})

#define IQ_MAXSIZE 2

typedef struct {
  int data[IQ_MAXSIZE];
  int start;
  int end;
  int size;
} Queue;

typedef struct {
  int x;
  int y;
} Vec2;

enum Direction { UP, DOWN, LEFT, RIGHT };

int c, // char counter
    i; // int counter

Vec2 vpPos = {0, 0};
Vec2 vpDim = {MAX_VP_W, MAX_VP_H};
int gridW = 1, gridH = 1;
int tail, head;
Vec2 apple = {29, 33};

int dir = DOWN;
Queue iq;

void printGrid(uint8_t grid[], int gridW, int gridH) {
  for (int y = 0; y < gridH; y++) {
    for (int x = 0; x < gridW; x++) {
      uint8_t c = grid[y * gridW + x];
      putchar(c ? c : '.');
    }
    putchar('\n');
  }
}

void circularAdd(int *a, int b) {
  *a = (*a + b + gridW * gridH) %
       (gridW * gridH); // just because I can't mmap circular buffer in wasm
}

int main(int argc, char *argv[]) {
  srand(time(NULL));

  FILE *f = fopen("main.c", "r");
  if (!f) {
    return 1;
  }

  int colCount = 0;
  int rowCount = 0;
  int col = 0;
  while ((c = fgetc(f)) != EOF) {
    if (c == '\n') {
      (rowCount)++;
      if (col > colCount)
        colCount = col;
      col = 0;
    } else {
      col++;
    }
  }

  if (col > 0) {
    (rowCount)++;
    if (col > colCount)
      colCount = col;
  }

  rewind(f);

  // init grid
  gridW = colCount + 2 * MARGIN_X;
  gridH = rowCount + 2 * MARGIN_Y;
  printf("gridW %i, gridH %i\n", gridW, gridH);
  uint8_t grid[gridW * gridH];

  memset(grid, 0, gridW * MARGIN_Y); // top margin
  int y = MARGIN_Y;

  memset(grid + y * gridW, 0, MARGIN_X); // first line left margin
  int x = MARGIN_X;

  while ((c = fgetc(f)) != EOF) {
    if (c == '\n') {
      memset(grid + y * gridW + x, 0, gridW - x); // fill rest of line

      y++;

      memset(grid + y * gridW, 0, MARGIN_X); // left margin
      x = MARGIN_X;
      continue;
    }

    if (c == ' ') {
      grid[y * gridW + x] = 0;
    } else {
      grid[y * gridW + x] = c;
    }

    x++;
  }

  memset(grid + y * gridW, 0, gridW * MARGIN_Y); // bottom margin
  y += MARGIN_Y;

  fclose(f);

  // init snake
  tail = 0; // excl
  head = SNAKE_INIT_SIZE;
  Vec2 snake[gridW * gridH];
  Vec2 pos = SNAKE_INIT_POS;
  for (int i = head; i != tail; i--) {
    printf("pos for %i: %i, %i\n", i, pos.x, pos.y);
    snake[i] = pos;
    pos.y -= 1;
  }

  // init queue
  iq.start = 0;
  iq.end = -1;
  iq.size = 0;

  // init viewport
  if (vpDim.y > gridW)
    vpDim.x = gridW;
  if (vpDim.y > gridH)
    vpDim.y = gridH;
  printf("vp width %i, vp height %i\n", vpDim.x, vpDim.y);

  vpPos.x = SNAKE_INIT_POS.x - vpDim.x / 2;
  if (vpPos.x < 0)
    vpPos.x = 0;
  if (vpPos.x + vpDim.x > gridW)
    vpPos.x = gridW - vpDim.x;
  vpPos.y = SNAKE_INIT_POS.y - vpDim.y / 2;
  if (vpPos.y < 0)
    vpPos.y = 0;
  if (vpPos.y + vpDim.y > gridH)
    vpPos.y = gridH - vpDim.y;
  printf("init vp %i,%i\n", vpPos.x, vpPos.y);

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
    return 1;
  }

  SDL_Window *win = SDL_CreateWindow(
      "SDL Checkerboard", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      vpDim.x * CELL_SIZE, vpDim.y * CELL_SIZE, 0);

  if (!win) {
    fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
    SDL_Quit();
    return 2;
  }

  SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
  if (!ren) {
    fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 3;
  }

  int running = 1;
  SDL_Event e;

  int delta = 0;
  while (running) {
    delta++;
    // event
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        running = 0;

      if (e.type == SDL_KEYDOWN) {

        int last;
        if (iq.end >= 0) {
          last = iq.data[iq.end];
        } else {
          last = -1;
        }

        int d = -1;
        switch (e.key.keysym.sym) {
        // add move buffer and disable illegal move
        case SDLK_UP:
          if (last == DOWN)
            break;
          d = UP;
          break;
        case SDLK_DOWN:
          if (last == UP)
            break;
          d = DOWN;
          break;
        case SDLK_LEFT:
          if (last == RIGHT)
            break;
          d = LEFT;
          break;
        case SDLK_RIGHT:
          if (last == LEFT)
            break;
          d = RIGHT;
          break;
        }

        if (d != -1 && iq.size != IQ_MAXSIZE) {
          iq.end = (iq.end + 1) % IQ_MAXSIZE;
          iq.data[iq.end] = d;
          iq.size++;
        }
      }
    }

    // game loop
    if (delta > 6) {
      if (iq.size != 0) {
        dir = iq.data[iq.start];
        iq.start = (iq.start + 1) % IQ_MAXSIZE;
        iq.size--;
      }

      pos = snake[head];
      switch (dir) {
      case UP:
        pos.y--;
        break;
      case DOWN:
        pos.y++;
        break;
      case LEFT:
        pos.x--;
        break;
      case RIGHT:
        pos.x++;
        break;
      }

      if (pos.x < 0 || pos.x >= gridW || pos.y < 0 || pos.y >= gridH ||
          grid[pos.y * gridW + pos.x] != 0) {
        running = 0;
        break;
      }

      circularAdd(&head, 1);
      snake[head] = pos;

      if (pos.x == apple.x && pos.y == apple.y) {
        grid[apple.y * gridW + apple.x] = 0;
        apple.x = rand() % gridW;
        apple.y = rand() % gridH;
        printf("%i,%i\n", apple.x, apple.y);
      } else {
        circularAdd(&tail, 1);
      }

      // viewport shifting
      if (pos.x < vpPos.x + VP_PAD_X && vpPos.x > 0)
        vpPos.x--;
      if (pos.x > vpPos.x + vpDim.x - VP_PAD_X && vpPos.x + vpDim.x < gridW)
        vpPos.x++;
      if (pos.y < vpPos.y + VP_PAD_Y && vpPos.y > 0)
        vpPos.y--;
      if (pos.y > vpPos.y + vpDim.y - VP_PAD_Y && vpPos.y + vpDim.y < gridH)
        vpPos.y++;

      delta -= 10;
    }

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    // draw grid
    for (int y = 0; y < vpDim.y; y++) {
      for (int x = 0; x < vpDim.x; x++) {
        if (grid[(y + vpPos.y) * gridW + (x + vpPos.x)] != 0)
          SDL_SetRenderDrawColor(ren, 240, 240, 240, 255);
        else
          SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);

        SDL_Rect cell = {x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE};
        SDL_RenderFillRect(ren, &cell);
      }
    }
    // draw apple
    if (apple.x >= vpPos.x && apple.x <= vpPos.x + vpDim.x &&
        apple.y >= vpPos.y && apple.y <= vpPos.y + vpDim.y) {
      SDL_SetRenderDrawColor(ren, 255, 0, 0, 255);
      SDL_Rect cell = {(apple.x - vpPos.x) * CELL_SIZE,
                       (apple.y - vpPos.y) * CELL_SIZE, CELL_SIZE, CELL_SIZE};
      SDL_RenderFillRect(ren, &cell);
    }
    // draw snake
    SDL_SetRenderDrawColor(ren, 0, 255, 0, 255);
    i = head;
    while (i != tail) {
      pos = snake[i];
      i = (i - 1 + gridW * gridH) %
          (gridW * gridH); // just because I can't mmap circular buffer in wasm

      if (pos.x < vpPos.x && apple.x > vpPos.x + vpDim.x && apple.y < vpPos.y &&
          pos.y > vpPos.y + vpDim.y)
        continue;
      SDL_Rect cell = {(pos.x - vpPos.x) * CELL_SIZE,
                       (pos.y - vpPos.y) * CELL_SIZE, CELL_SIZE, CELL_SIZE};
      SDL_RenderFillRect(ren, &cell);
    }

    SDL_RenderPresent(ren);
    SDL_Delay(16); // ~60 FPS
  }

  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();

  return 0;
}
