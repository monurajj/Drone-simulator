#include "robot.h"

#include <stdlib.h>

Robot* create_robot(int x, int y) {
    Robot* r = (Robot*)malloc(sizeof(Robot));
    if (!r) return NULL;
    r->x = x;
    r->y = y;
    return r;
}

void free_robot(Robot* r) {
    free(r);
}

static int clamp_int(int v, int lo, int hi) {
    // Clamp keeps the robot inside bounds even if a move would go out-of-range.
    // Alternative approach: "reject move" (only apply the move if next position is valid).
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void apply_move(Robot* r, Grid* grid, int dx, int dy) {
    if (!r || !grid) return;
    if (grid->width <= 0 || grid->height <= 0) return;

    int next_x = r->x + dx;
    int next_y = r->y + dy;

    // Enforce grid boundaries here so callers don't need to duplicate checks.
    r->x = clamp_int(next_x, 0, grid->width - 1);
    r->y = clamp_int(next_y, 0, grid->height - 1);
}

void move_up(Robot* r, Grid* grid) { apply_move(r, grid, 0, -1); }
void move_down(Robot* r, Grid* grid) { apply_move(r, grid, 0, 1); }
void move_left(Robot* r, Grid* grid) { apply_move(r, grid, -1, 0); }
void move_right(Robot* r, Grid* grid) { apply_move(r, grid, 1, 0); }

