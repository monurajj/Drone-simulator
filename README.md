## C Robot Simulator (Terminal, 2D) — End-to-end phases (0 → 6)

This project is a **terminal-based 2D Robot Simulator** written in **C** with a modular architecture designed to later rely on **custom-built libraries** (string/memory/math/render/input).  

- **Phase 0**: Project structure + entry program (no simulator loop yet)
- **Phase 1**: Grid system (dynamic 2D grid, print)
- **Phase 2**: Robot system (position + movement constrained by grid)
- **Phase 3**: Render engine (clear screen + redraw)
- **Phase 4**: Input system (real-time keys: W/A/S/D/Q)
- **Phase 5**: Game loop (continuous simulation + timing)
- **Phase 6**: Custom libraries (replace standard helpers)

---

## Project goals (end-to-end)

- **Modular design**: separate concerns into `grid`, `robot`, `render`, `input`, and `lib`.
- **Low-level fundamentals**: dynamic allocation for the grid, explicit initialization and cleanup.
- **Real-time interaction**: input → state update → redraw loop (Phase 4–5).
- **Minimal dependencies**: do not rely on external libraries; progressively replace common helpers with custom `lib/` code (Phase 6).

---

## Folder structure (Phase 0 baseline)

The expected structure:

```text
robot-simulator/
├── src/
│   ├── main.c
│   ├── grid.c
│   ├── robot.c
│   ├── render.c
│   ├── input.c
├── include/
│   ├── grid.h
│   ├── robot.h
│   ├── render.h
│   ├── input.h
├── lib/
│   ├── my_string.c
│   ├── my_memory.c
│   ├── my_math.c
├── build/
├── Makefile
└── README.md
```

### Responsibility split

- **`src/grid.*`**: grid creation, reset/clear, printing, cleanup.
- **`src/robot.*`**: robot state and movement logic (bounded).
- **`src/render.*`**: rendering (Phase 3).
- **`src/input.*`**: real-time keyboard input (Phase 4).
- **`lib/*.c`**: custom libraries (Phase 6).

---

## Build & run

### Build

The Makefile compiles all `.c` files into an executable named:

- **`robot_sim`**

Typical usage:

```bash
make
```

### Run

```bash
./robot_sim
```

### Clean

```bash
make clean
```

---

## Deep dive (understand every line)

If you want a detailed explanation of the current codebase (functions, important lines, alternatives, and reasoning), read:

- `docs/UNDERSTANDING.md`

---

## SDL2 GUI build (native window)

This repo also supports a simple SDL2-based frontend that opens a window and lets you control the robot with **W/A/S/D** (or arrow keys), quit with **Q** or **ESC**.

### Install SDL2

- macOS (Homebrew):

```bash
brew install sdl2
```

### Build SDL app

```bash
make sdl
```

This produces:

- **`robot_sim_sdl`**

### Run SDL app

```bash
./robot_sim_sdl
```

---

## Phase 0 — Entry program (no logic yet)

### Requirement

In `src/main.c`, implement a minimal program:

- Has a `main()` function
- Uses **only** `stdio.h` (for Phase 0)
- Prints:

```text
Robot Simulator Started
```

This confirms the build pipeline and executable wiring work before adding systems.

---

## Phase 1 — Grid system

### Concept

The grid is a dynamically allocated 2D structure that stores characters:

- `'.'` for empty cells
- (Phase 2) `'R'` for the robot

Example (5x3):

```text
. . . . .
. . . . .
. . . . .
```

### Data model

Define in `include/grid.h`:

- **`Grid` struct**

```c
typedef struct Grid {
    int width;
    int height;
    char** cells;
} Grid;
```

### API (Phase 1)

Implement in `src/grid.c` and declare in `include/grid.h`:

```c
Grid* create_grid(int width, int height);
void free_grid(Grid* grid);
void clear_grid(Grid* grid);
void print_grid(Grid* grid);
```

### Behavior requirements

- **`create_grid(width, height)`**
  - Allocates a `Grid` struct via `malloc`
  - Allocates `cells` as an array of `height` rows
  - Allocates each row as an array of `width` characters
  - Initializes every cell to `'.'`

- **`clear_grid(grid)`**
  - Sets every cell back to `'.'`
  - Does not free memory

- **`print_grid(grid)`**
  - Prints the grid to stdout in a readable layout
  - Recommended formatting: each row on a new line, separated by spaces:
    - Example row: `. . . . .`

- **`free_grid(grid)`**
  - Frees every row
  - Frees `cells`
  - Frees `grid`

### Phase 1 test (in `main.c`)

- Create a **5x5** grid
- Print it

Expected output shape (exact spacing may vary, but must show a 5x5 of `.`):

```text
. . . . .
. . . . .
. . . . .
. . . . .
. . . . .
```

---

## Phase 2 — Robot system

### Concept

The robot is a small state object (x,y). Movement updates its position **without leaving the grid**.

### Data model

Define in `include/robot.h`:

```c
typedef struct Robot {
    int x;
    int y;
} Robot;
```

### API (Phase 2)

Implement in `src/robot.c` and declare in `include/robot.h`:

```c
Robot* create_robot(int x, int y);
void move_up(Robot* r);
void move_down(Robot* r);
void move_left(Robot* r);
void move_right(Robot* r);
```

### Boundary rule (critical)

Robot movement must be constrained to the grid dimensions:

- \(0 \le x < grid->width\)
- \(0 \le y < grid->height\)

Because the move functions in this phase do not accept `Grid*` parameters, the project should enforce bounds in one of these ways (choose one and keep it consistent):

- **Option A (recommended for clarity)**: Update signatures to pass grid bounds
  - Example: `void move_up(Robot* r, Grid* g);`
- **Option B**: Keep move signatures as-is, but enforce bounds in the caller
  - Example: compute next position in `main.c`, then clamp/apply

This repo’s Phase 2 spec expects the end result: **robot never prints outside the grid**.

### Updating the grid with the robot

After movement, the grid should show the robot:

- The cell at `(r->x, r->y)` must contain `'R'`
- All other cells should be `'.'` (use `clear_grid()` before placing the robot)

Placement can be implemented as either:

- A helper like `place_robot(Grid* g, Robot* r)` (declared in `grid.h` or `robot.h`), or
- Logic in `main.c` for Phase 2 testing

### Phase 2 test (in `main.c`)

Test scenario:

- Create grid 5x5
- Create robot at center:
  - `x = 2`, `y = 2`
- Clear grid, place `'R'`, print
- Move robot right once (to `x = 3`, `y = 2`)
- Clear grid, place `'R'`, print again

Expected output should show `R` moving one cell to the right between the two prints.

---

## Notes (what is intentionally NOT in scope yet)

- **Phase 3** rendering loop (screen clear + redraw)
- **Phase 4** real-time keyboard input (termios/getch)
- **Phase 5** game loop + timing (`usleep`)
- **Phase 6** custom libs replacing standard functions

These phases will be documented and implemented after Phase 0–2 are complete.

---

## Phase 3 — Render engine

### Goal

Provide a **game-like redraw** experience by clearing the terminal and printing the updated grid each frame.

### API (Phase 3)

Declare in `include/render.h`, implement in `src/render.c`:

```c
void render(Grid* grid);
```

### Behavior requirements

- **Clear the terminal before printing**:
  - On macOS/Linux: `system("clear")`
  - On Windows: `system("cls")`
- Print the grid every frame by calling `print_grid(grid)` (or equivalent).

### Phase 3 test

- Place robot at some position
- Call `render(grid)`
- Move robot and call `render(grid)` again
- The terminal should appear to update cleanly (no manual scrolling needed for basic interaction).

---

## Phase 4 — Input system (real-time)

### Goal

Capture **single key presses** without requiring ENTER, so the robot can be controlled in real time.

### Controls

- **W** → up
- **S** → down
- **A** → left
- **D** → right
- **Q** → quit

### API (Phase 4)

Declare in `include/input.h`, implement in `src/input.c`:

```c
char get_input(void);
```

### Behavior requirements

- `get_input()` returns a character for a single key press.
- On macOS/Linux: use **`termios`** to disable canonical mode and echo (typical getch-like behavior).
- On Windows: use `getch()` (or equivalent).

---

## Phase 5 — Game loop (continuous simulation)

### Goal

Combine input, update, and rendering into a stable loop that runs until the user quits.

### Loop requirement

Main loop structure:

- While running:
  - read input
  - update robot position
  - clear grid
  - place robot (`'R'`)
  - render grid
  - small delay (`usleep()` on macOS/Linux)

### Notes

- Keep the robot bounded inside the grid at all times.
- A small sleep reduces CPU usage and provides smoother interaction.

---

## Phase 6 — Custom libraries (replace standard helpers)

### Goal

Implement a minimal set of standard-like helpers in `lib/` and **use them instead of the standard library implementations** (internally).

### `lib/my_string.c`

Implement:

- `my_strlen`
- `my_strcpy`

Rules:

- Do **not** call standard `strlen`/`strcpy` internally.

### `lib/my_memory.c`

Implement:

- a `malloc` wrapper
- a `free` wrapper

Typical intent:

- centralized allocation (later: tracking, debugging, failure handling)

### `lib/my_math.c`

Implement:

- `my_abs`
- `my_min`
- `my_max`

Rules:

- Do **not** call standard math helpers internally.

---

## Final output (end-to-end goal)

When all phases are implemented, running `./robot_sim` should provide:

- A **2D grid** displayed in the terminal
- A robot shown as **`R`**
- **Real-time movement** using W/A/S/D without ENTER
- A clean **redraw** each frame (screen clears then prints)
- A continuous loop that quits on **Q**
- Internals structured cleanly across modules, with custom `lib/` helpers used where applicable

# c-robot-simulator
# c-robot-simulator
# Drone-simulator
