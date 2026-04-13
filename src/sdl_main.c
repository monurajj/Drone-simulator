#include <stdio.h>

#include "grid.h"
#include "robot.h"

#include <SDL.h>

static void draw_grid(SDL_Renderer* renderer, Grid* grid, Robot* robot, int cell_size) {
    if (!renderer || !grid || !robot) return;

    // Clear the backbuffer (we'll draw a full frame from scratch each loop).
    SDL_SetRenderDrawColor(renderer, 18, 18, 18, 255);
    SDL_RenderClear(renderer);

    for (int y = 0; y < grid->height; y++) {
        for (int x = 0; x < grid->width; x++) {
            SDL_Rect r = {.x = x * cell_size, .y = y * cell_size, .w = cell_size, .h = cell_size};

            // Cell background (empty cell).
            SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
            SDL_RenderFillRect(renderer, &r);

            // Grid line (visual separation between cells).
            SDL_SetRenderDrawColor(renderer, 70, 70, 70, 255);
            SDL_RenderDrawRect(renderer, &r);
        }
    }

    // Robot is drawn as a colored cell. (Later you could replace this with a sprite/texture.)
    SDL_Rect rr = {.x = robot->x * cell_size, .y = robot->y * cell_size, .w = cell_size, .h = cell_size};
    SDL_SetRenderDrawColor(renderer, 220, 60, 60, 255);
    SDL_RenderFillRect(renderer, &rr);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &rr);

    // Present swaps backbuffer → screen (double buffering).
    SDL_RenderPresent(renderer);
}

int main(void) {
    printf("Robot Simulator Started (SDL)\n");

    const int width = 20;
    const int height = 15;
    const int cell_size = 32;

    Grid* grid = create_grid(width, height);
    if (!grid) {
        printf("Failed to create grid\n");
        return 1;
    }

    Robot* robot = create_robot(width / 2, height / 2);
    if (!robot) {
        printf("Failed to create robot\n");
        free_grid(grid);
        return 1;
    }

    // SDL_Init sets up SDL subsystems. We only need video here.
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        free_robot(robot);
        free_grid(grid);
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Robot Simulator (SDL2)",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width * cell_size,
        height * cell_size,
        SDL_WINDOW_SHOWN);
    if (!window) {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        free_robot(robot);
        free_grid(grid);
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        printf("SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        free_robot(robot);
        free_grid(grid);
        return 1;
    }

    int running = 1;
    while (running) {
        SDL_Event e;
        // SDL input comes in as events. We poll until the queue is empty each frame.
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_q:
                    case SDLK_ESCAPE:
                        running = 0;
                        break;
                    case SDLK_w:
                    case SDLK_UP:
                        move_up(robot, grid);
                        break;
                    case SDLK_s:
                    case SDLK_DOWN:
                        move_down(robot, grid);
                        break;
                    case SDLK_a:
                    case SDLK_LEFT:
                        move_left(robot, grid);
                        break;
                    case SDLK_d:
                    case SDLK_RIGHT:
                        move_right(robot, grid);
                        break;
                    default:
                        break;
                }
            }
        }

        draw_grid(renderer, grid, robot, cell_size);
        // Small delay prevents a tight loop when vsync is off and keeps CPU usage reasonable.
        SDL_Delay(10);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    free_robot(robot);
    free_grid(grid);
    return 0;
}

