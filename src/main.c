#include <stdio.h>

#ifndef _WIN32
#include <unistd.h>
#endif

#include "grid.h"
#include "input.h"
#include "robot.h"
#include "render.h"

static void place_robot(Grid* grid, Robot* robot) {
    if (!grid || !robot) return;
    if (!grid->cells) return;
    // Safety checks: if someone changes movement logic later, we still avoid out-of-bounds writes.
    if (robot->x < 0 || robot->x >= grid->width) return;
    if (robot->y < 0 || robot->y >= grid->height) return;
    grid->cells[robot->y][robot->x] = 'R';
}

int main(void) {
    printf("Robot Simulator Started\n");

    Grid* grid = create_grid(5, 5);
    if (!grid) {
        printf("Failed to create grid\n");
        return 1;
    }

    Robot* robot = create_robot(2, 2);
    if (!robot) {
        printf("Failed to create robot\n");
        free_grid(grid);
        return 1;
    }

    input_init();

    int running = 1;
    while (running) {
        char c = get_input();
        // Input is non-blocking. If no key is pressed, c==0 and we just render the next frame.
        if (c == 'q' || c == 'Q') {
            running = 0;
        } else if (c == 'w' || c == 'W') {
            move_up(robot, grid);
        } else if (c == 's' || c == 'S') {
            move_down(robot, grid);
        } else if (c == 'a' || c == 'A') {
            move_left(robot, grid);
        } else if (c == 'd' || c == 'D') {
            move_right(robot, grid);
        }

        clear_grid(grid);
        place_robot(grid, robot);
        render(grid);

#ifdef _WIN32
        // Windows sleep will be implemented later if needed.
#else
        // Small delay keeps CPU usage reasonable and makes animation smoother.
        usleep(50000);
#endif
    }

    input_shutdown();

    free_robot(robot);
    free_grid(grid);

    return 0;
}

