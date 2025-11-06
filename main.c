#include <SDL2/SDL.h>
#include <stdio.h>

#define CELL_SIZE 16

int main(int argc, char *argv[]) {
  FILE *f =
      fopen("main.c", "r");
  if (!f) {
    perror("can't open source code");
    return 1;
  }

  char ligne[256]; 
  while (fgets(ligne, sizeof(ligne), f)) {
    printf("%s", ligne); 
  }

  fclose(f);

  return 0;
}
