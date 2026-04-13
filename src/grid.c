#include "grid.h"

#include <stdio.h>
#include <stdlib.h>

static void free_rows(Grid* grid, int rows_allocated) {
    if (!grid || !grid->cells) return;
    for (int y = 0; y < rows_allocated; y++) {
        free(grid->cells[y]);
        grid->cells[y] = NULL;
    }
}

Grid* create_grid(int width, int height) {
    if (width <= 0 || height <= 0) return NULL;

    Grid* grid = (Grid*)malloc(sizeof(Grid));
    if (!grid) return NULL;

    grid->width = width;
    grid->height = height;
    grid->cells = NULL;

    grid->cells = (char**)malloc(sizeof(char*) * (size_t)height);
    if (!grid->cells) {
        free(grid);
        return NULL;
    }

    for (int y = 0; y < height; y++) {
        grid->cells[y] = (char*)malloc(sizeof(char) * (size_t)width);
        if (!grid->cells[y]) {
            free_rows(grid, y);
            free(grid->cells);
            free(grid);
            return NULL;
        }

        for (int x = 0; x < width; x++) {
            grid->cells[y][x] = '.';
        }
    }

    return grid;
}

void free_grid(Grid* grid) {
    if (!grid) return;
    if (grid->cells) {
        free_rows(grid, grid->height);
        free(grid->cells);
        grid->cells = NULL;
    }
    free(grid);
}

void clear_grid(Grid* grid) {
    if (!grid || !grid->cells) return;
    for (int y = 0; y < grid->height; y++) {
        for (int x = 0; x < grid->width; x++) {
            grid->cells[y][x] = '.';
        }
    }
}

void print_grid(Grid* grid) {
    if (!grid || !grid->cells) return;
    for (int y = 0; y < grid->height; y++) {
        for (int x = 0; x < grid->width; x++) {
            putchar(grid->cells[y][x]);
            if (x < grid->width - 1) putchar(' ');
        }
        putchar('\n');
    }
}

