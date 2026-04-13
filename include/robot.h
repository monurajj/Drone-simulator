#ifndef ROBOT_H
#define ROBOT_H

#include "grid.h"

typedef struct Robot {
    int x;
    int y;
} Robot;

Robot* create_robot(int x, int y);
void free_robot(Robot* r);

void move_up(Robot* r, Grid* grid);
void move_down(Robot* r, Grid* grid);
void move_left(Robot* r, Grid* grid);
void move_right(Robot* r, Grid* grid);

#endif

