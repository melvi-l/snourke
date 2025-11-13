#include "src/game.h"

int main(void) {
  State game;

  printf("Hello, World !\n");

  game_init(&game);
  game_loop(&game);
  game_destroy(&game);
  return 0;
}
