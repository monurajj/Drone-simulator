# Understanding the codebase (line-by-line guide)

This document explains **every file and function** in the current codebase (Phases 1–5 + SDL2 GUI), including:

- **What each function does**
- **Why key lines exist**
- **Alternative ways** to implement the same thing (and trade-offs)

If you want to learn systems C, read this top-to-bottom while keeping the code open.

---

## What exists today (scope)

- **Terminal simulator**: `robot_sim`
  - Grid + Robot logic
  - Terminal render (`system("clear")`)
  - Real-time input with `termios` (macOS/Linux)
  - Game loop with `usleep`
- **SDL2 GUI simulator**: `robot_sim_sdl`
  - Same Grid + Robot logic
  - SDL window rendering + SDL input polling

---

## Build targets (how code becomes executables)

### `Makefile` (how compilation is wired)

Read this file first because it controls what gets compiled and linked.

Key idea:
- A **`.c` file** is compiled into a **`.o` object file**
- Multiple `.o` files are linked into an **executable**

Relevant code:

```1:53:Makefile
CC := cc
CFLAGS := -Wall -Wextra -Wpedantic -Iinclude -std=c11

BUILD_DIR := build
TARGET := robot_sim

SRC := $(wildcard src/*.c)
SRC_NO_SDL := $(filter-out src/sdl_main.c,$(SRC))

OBJ := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRC_NO_SDL))

SDL_TARGET := robot_sim_sdl
SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
SDL_LIBS := $(shell sdl2-config --libs 2>/dev/null)
SDL_OBJ := \
	$(BUILD_DIR)/src/grid.o \
	$(BUILD_DIR)/src/robot.o \
	$(BUILD_DIR)/src/sdl_main.o

.PHONY: all clean sdl

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(SDL_TARGET)

sdl: $(SDL_TARGET)

$(SDL_TARGET): $(SDL_OBJ)
	@if [ -z "$(SDL_CFLAGS)" ] || [ -z "$(SDL_LIBS)" ]; then \
		echo "SDL2 not found. Install SDL2 and ensure sdl2-config is available."; \
		echo "macOS (Homebrew): brew install sdl2"; \
		exit 1; \
	fi
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $^ $(SDL_LIBS) -o $@

$(BUILD_DIR)/src/sdl_main.o: src/sdl_main.c
	@mkdir -p $(dir $@)
	@if [ -z "$(SDL_CFLAGS)" ] || [ -z "$(SDL_LIBS)" ]; then \
		echo "SDL2 not found. Install SDL2 and ensure sdl2-config is available."; \
		echo "macOS (Homebrew): brew install sdl2"; \
		exit 1; \
	fi
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@
```

#### Line-by-line notes (important parts)

- **Lines 1–2 (`CC`, `CFLAGS`)**
  - **What**: defines compiler and warnings/flags.
  - **Why**: `-Wall -Wextra -Wpedantic` forces cleaner C; `-Iinclude` lets `#include "grid.h"` find headers; `-std=c11` pins a standard.
  - **Alternatives**:
    - Use `clang` or `gcc` explicitly.
    - Add `-O2` for optimization, `-g` for debugging.

- **Lines 4–6 (`BUILD_DIR`, `TARGET`)**
  - **What**: output directory for object files, and the terminal executable name.
  - **Why**: keeps build outputs out of `src/`.
  - **Alternatives**: `build/obj/` separation, or separate debug/release dirs.

- **Lines 7–10 (`SRC`, `SRC_NO_SDL`, `OBJ`)**
  - **What**: auto-discovers `src/*.c`, then excludes `src/sdl_main.c` from the terminal build.
  - **Why**: terminal build shouldn’t require SDL2 headers/libs.
  - **Alternatives**:
    - Explicitly list files instead of `wildcard` (more verbose but more controlled).
    - Split sources into `src/terminal/` and `src/sdl/`.

- **Lines 12–18 (SDL variables)**
  - **What**: sets up the SDL executable and uses `sdl2-config` to get compile/link flags.
  - **Why**: avoids hardcoding SDL include/lib paths.
  - **Alternatives**:
    - Use `pkg-config --cflags --libs sdl2`
    - Use CMake (common in cross-platform C projects)

- **Lines 24–29 (object rule)**
  - **What**: pattern rule to compile any `.c` into `build/<path>.o`.
  - **Why**: one rule covers all compilation.
  - **Alternative**: separate rules per folder for finer control.

- **Lines 36–51 (SDL build)**
  - **What**: builds `robot_sim_sdl` and checks SDL2 is installed.
  - **Why**: gives a friendly error instead of a cryptic compile failure.

---

## Core data structures and logic

### `include/grid.h` (the Grid type + public API)

```1:17:include/grid.h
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
```

#### Why each line exists

- **Lines 1–2 / 15 (`#ifndef`, `#define`, `#endif`)**
  - **What**: header guard.
  - **Why**: prevents “redefinition” errors if the header is included multiple times.
  - **Alternatives**: `#pragma once` (simpler but non-standard, though widely supported).

- **Lines 4–8 (`Grid` struct)**
  - **What**: holds grid dimensions and the 2D cell storage.
  - **Why `char**`**: it’s a “pointer-to-row-pointers” layout: `cells[y][x]`.
  - **Alternatives**:
    - **Single contiguous block**: `char* cells;` and index `cells[y*width + x]` (more cache-friendly, simpler frees).
    - **Fixed-size array**: only if dimensions are compile-time constants (not flexible).

- **Lines 10–13 (API)**
  - **What**: functions you can call from other files.
  - **Why**: keeps implementation in `.c` and exposes a clean interface.

### `src/grid.c` (Grid implementation)

```1:77:src/grid.c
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
```

#### Function-by-function explanation

- **`static void free_rows(...)` (lines 6–12)**
  - **What**: helper to free rows that were already allocated.
  - **Why `static`**: limits visibility to this file (private helper).
  - **Why used**: if row allocation fails mid-way, we must free partial work.
  - **Alternative**: allocate as one contiguous block → only one free.

- **`create_grid` (lines 14–45)**
  - **Lines 15**: rejects invalid sizes early.
  - **Lines 17–22**: allocates the `Grid` struct and initializes fields.
  - **Lines 24–28**: allocates the array of row pointers (`height` pointers).
  - **Lines 30–42**: allocates each row and fills with `'.'`.
  - **Error handling**: on failure, frees everything allocated so far and returns `NULL`.
  - **Alternative design**:
    - Use `calloc` to get zero-initialized memory.
    - Store `cells` as a 1D block for speed and simpler memory management.

- **`free_grid` (lines 47–55)**
  - **What**: full cleanup of grid memory.
  - **Why checks**: allows safe calls even if `grid` is `NULL`.

- **`clear_grid` (lines 57–64)**
  - **What**: resets all cells to `'.'`.
  - **Why**: in the game loop, you clear then place the robot.
  - **Alternative**: maintain a “robot position” separate and render without mutating the grid (more advanced).

- **`print_grid` (lines 66–75)**
  - **What**: prints rows with spaces; uses `putchar` for single chars.
  - **Alternative**: build a string buffer and write once (fewer syscalls, faster).

---

### `include/robot.h` (Robot type + movement API)

```1:21:include/robot.h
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
```

#### Why include `grid.h` here?
- Because movement needs grid bounds (`width`, `height`).
- Alternative: pass width/height as ints, or store bounds inside `Robot` (less clean).

### `src/robot.c` (movement + bounds)

```1:39:src/robot.c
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
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void apply_move(Robot* r, Grid* grid, int dx, int dy) {
    if (!r || !grid) return;
    if (grid->width <= 0 || grid->height <= 0) return;

    int next_x = r->x + dx;
    int next_y = r->y + dy;

    r->x = clamp_int(next_x, 0, grid->width - 1);
    r->y = clamp_int(next_y, 0, grid->height - 1);
}

void move_up(Robot* r, Grid* grid) { apply_move(r, grid, 0, -1); }
void move_down(Robot* r, Grid* grid) { apply_move(r, grid, 0, 1); }
void move_left(Robot* r, Grid* grid) { apply_move(r, grid, -1, 0); }
void move_right(Robot* r, Grid* grid) { apply_move(r, grid, 1, 0); }
```

#### Key design choice: clamp vs “reject move”

We clamp positions into `[0..width-1]` / `[0..height-1]`.

- **Why**: simplest guarantee: robot never leaves the grid.
- **Alternative**: “reject move”:
  - Only apply the move if the next position is inside bounds.
  - This can feel more correct for grid movement (no snapping), but needs explicit checks.

---

## Terminal I/O (Phases 3–5)

### `include/render.h` + `src/render.c` (clear screen + print)

```1:10:include/render.h
#ifndef RENDER_H
#define RENDER_H

#include "grid.h"

void render(Grid* grid);

#endif
```

```1:14:src/render.c
#include "render.h"

#include <stdlib.h>

void render(Grid* grid) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    print_grid(grid);
}
```

#### Why `system("clear")`?
- **What**: runs a shell command to clear the terminal.
- **Why**: easiest way to get a game-like redraw.
- **Alternatives**:
  - ANSI escape codes: `printf("\033[H\033[J");` (faster, no shell, more “systems” correct)
  - `ncurses` (powerful terminal UI library, but adds dependency)

### `include/input.h` + `src/input.c` (non-blocking key reads)

```1:13:include/input.h
#ifndef INPUT_H
#define INPUT_H

void input_init(void);
void input_shutdown(void);

// Returns 0 if no key is available (non-blocking).
// Otherwise returns the pressed key (e.g., 'w','a','s','d','q').
char get_input(void);

#endif
```

```1:51:src/input.c
#include "input.h"

#ifdef _WIN32
#include <conio.h>

void input_init(void) {}
void input_shutdown(void) {}

char get_input(void) {
    if (_kbhit()) return (char)_getch();
    return 0;
}

#else

#include <termios.h>
#include <unistd.h>

static struct termios g_old_termios;
static int g_termios_active = 0;

void input_init(void) {
    if (g_termios_active) return;

    if (tcgetattr(STDIN_FILENO, &g_old_termios) != 0) return;

    struct termios raw = g_old_termios;
    raw.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) return;
    g_termios_active = 1;
}

void input_shutdown(void) {
    if (!g_termios_active) return;
    tcsetattr(STDIN_FILENO, TCSANOW, &g_old_termios);
    g_termios_active = 0;
}

char get_input(void) {
    char c = 0;
    ssize_t n = read(STDIN_FILENO, &c, 1);
    if (n == 1) return c;
    return 0;
}

#endif
```

#### Why this works on macOS/Linux

- Disables:
  - **ICANON**: “canonical” mode (line-buffered input → requires ENTER)
  - **ECHO**: stops keys from being echoed to the terminal
- Sets:
  - `VMIN=0`, `VTIME=0` so `read()` returns immediately (non-blocking)

#### Alternatives

- Use `select()`/`poll()` for more explicit non-blocking IO.
- Use `ncurses` which has portable input helpers.

### `src/main.c` (the terminal game loop)

```1:72:src/main.c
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
        usleep(50000);
#endif
    }

    input_shutdown();

    free_robot(robot);
    free_grid(grid);

    return 0;
}
```

#### What the loop is doing (Phase 5)

Each frame:
1. Read input (if any)
2. Update robot position
3. Clear grid to `'.'`
4. Place `'R'` at robot position
5. Render (clear screen + print grid)
6. Sleep a bit to avoid maxing CPU

#### Alternatives

- Render only when input happens (less flicker, less work).
- Use a fixed timestep accumulator for stable simulation.
- Use ANSI cursor movement instead of clearing the whole screen.

---

## SDL2 GUI frontend (Option A)

### `src/sdl_main.c`

```1:135:src/sdl_main.c
#include <stdio.h>

#include "grid.h"
#include "robot.h"

#include <SDL.h>

static void draw_grid(SDL_Renderer* renderer, Grid* grid, Robot* robot, int cell_size) {
    if (!renderer || !grid || !robot) return;

    SDL_SetRenderDrawColor(renderer, 18, 18, 18, 255);
    SDL_RenderClear(renderer);

    for (int y = 0; y < grid->height; y++) {
        for (int x = 0; x < grid->width; x++) {
            SDL_Rect r = {.x = x * cell_size, .y = y * cell_size, .w = cell_size, .h = cell_size};

            // Cell background
            SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
            SDL_RenderFillRect(renderer, &r);

            // Grid line
            SDL_SetRenderDrawColor(renderer, 70, 70, 70, 255);
            SDL_RenderDrawRect(renderer, &r);
        }
    }

    // Robot
    SDL_Rect rr = {.x = robot->x * cell_size, .y = robot->y * cell_size, .w = cell_size, .h = cell_size};
    SDL_SetRenderDrawColor(renderer, 220, 60, 60, 255);
    SDL_RenderFillRect(renderer, &rr);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &rr);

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
        SDL_Delay(10);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    free_robot(robot);
    free_grid(grid);
    return 0;
}
```

#### Why SDL2 uses event polling

- Terminal input is “read from stdin”.
- SDL input comes as **events** (keyboard/mouse/window close).

Alternatives:
- Use `SDL_GetKeyboardState(NULL)` for “current key held down” movement.
- Use a fixed timestep and move based on time + key state for smoother continuous movement.

---

## “What else is in the repo?” (build artifacts & ignore rules)

### `.gitignore`

```1:4:.gitignore
build/
*.o
robot_sim
```

- **Why**: don’t commit compiled outputs.
- You may also want to add `robot_sim_sdl` here.

---

## Suggested learning exercise (to confirm understanding)

Try these small changes (one at a time) and observe behavior:

- Change the grid size in `src/main.c` from `5x5` to `10x10`.
- In `robot.c`, replace clamping with “reject moves” (don’t move if it would go outside).
- In `render.c`, replace `system("clear")` with ANSI codes and compare flicker.
- In SDL, replace event-based movement with key-state based movement.

