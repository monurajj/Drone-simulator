#ifndef GRID_H
#define GRID_H

typedef struct Grid {
    int width;
    int height;
    char** cells;
} Grid;

Grid* create_grid(int width, int height);
void free_grid(Grid* grid);
void clear_grid(Grid* grid);
void print_grid(Grid* grid);

#endif

