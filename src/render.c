#include "render.h"

#include <stdlib.h>

void render(Grid* grid) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    // We print after clearing to create a simple "redraw" effect.
    // Alternative: ANSI escape codes (\033[H\033[J) avoid spawning a shell via system().
    print_grid(grid);
}

