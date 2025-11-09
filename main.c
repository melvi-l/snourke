#include <SDL2/SDL.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_render.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define CELL_SIZE 8
#define MARGIN_H 8
#define MARGIN_V 8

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

int gridW = 1, gridH = 1;
int tail, head;
Vec2 apple = {29, 33};

int dir = DOWN;
Queue inputQueue;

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

  // init
  gridW = colCount + 2 * MARGIN_H;
  gridH = rowCount + 2 * MARGIN_V;
  printf("%i, %i", gridW, gridH);
  uint8_t grid[gridW * gridH];

  memset(grid, 0, gridW * MARGIN_V); // top margin
  int y = MARGIN_V;

  memset(grid + y * gridW, 0, MARGIN_H); // first line left margin
  int x = MARGIN_H;

  while ((c = fgetc(f)) != EOF) {
    if (c == '\n') {
      memset(grid + y * gridW + x, 0, gridW - x); // fill rest of line

      y++;

      memset(grid + y * gridW, 0, MARGIN_H); // left margin
      x = MARGIN_H;
      continue;
    }

    if (c == ' ') {
      grid[y * gridW + x] = 0;
    } else {
      grid[y * gridW + x] = c;
    }

    x++;
  }

  memset(grid + y * gridW, 0, gridW * MARGIN_V); // bottom margin
  y += MARGIN_V;

  fclose(f);

  tail = 0; // excl
  head = SNAKE_INIT_SIZE;
  Vec2 snake[gridW * gridH];
  Vec2 pos = SNAKE_INIT_POS;
  for (int i = head; i != tail; i--) {
    printf("pos for %i: %i, %i\n", i, pos.x, pos.y);
    snake[i] = pos;
    pos.y -= 1;
  }

  inputQueue.start = 0;
  inputQueue.end = -1;
  inputQueue.size = 0;

  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
    return 1;
  }

  SDL_Window *win = SDL_CreateWindow("SDL Checkerboard", SDL_WINDOWPOS_CENTERED,
                                     SDL_WINDOWPOS_CENTERED, gridW * CELL_SIZE,
                                     gridH * CELL_SIZE, 0);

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
        int last = inputQueue.data[inputQueue.end];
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

        if (d != -1 && inputQueue.size != IQ_MAXSIZE) {
          inputQueue.end = (inputQueue.end + 1) % IQ_MAXSIZE;
          inputQueue.data[inputQueue.end] = d;
          inputQueue.size++;
        }
      }
    }

    // game loop
    if (delta > 6) {
      if (inputQueue.size != 0) {
        dir = inputQueue.data[inputQueue.start];
        inputQueue.start = (inputQueue.start + 1) % IQ_MAXSIZE;
        inputQueue.size--;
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

      delta -= 10;
    }

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    // draw grid
    for (int y = 0; y < gridH; y++) {
      for (int x = 0; x < gridW; x++) {
        if (grid[y * gridW + x] != 0)
          SDL_SetRenderDrawColor(ren, 240, 240, 240, 255);
        else
          SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);

        SDL_Rect cell = {x * CELL_SIZE, y * CELL_SIZE, CELL_SIZE, CELL_SIZE};
        SDL_RenderFillRect(ren, &cell);
      }
    }
    // draw apple
    SDL_SetRenderDrawColor(ren, 255, 0, 0, 255);
    SDL_Rect cell = {apple.x * CELL_SIZE, apple.y * CELL_SIZE, CELL_SIZE,
                     CELL_SIZE};
    SDL_RenderFillRect(ren, &cell);
    // draw snake
    SDL_SetRenderDrawColor(ren, 0, 255, 0, 255);
    i = head;
    while (i != tail) {
      pos = snake[i];
      SDL_Rect cell = {pos.x * CELL_SIZE, pos.y * CELL_SIZE, CELL_SIZE,
                       CELL_SIZE};
      SDL_RenderFillRect(ren, &cell);

      i = (i - 1 + gridW * gridH) %
          (gridW * gridH); // just because I can't mmap circular buffer in wasm
    }

    SDL_RenderPresent(ren);
    SDL_Delay(16); // ~60 FPS
  }

  SDL_DestroyRenderer(ren);
  SDL_DestroyWindow(win);
  SDL_Quit();

  return 0;
}
