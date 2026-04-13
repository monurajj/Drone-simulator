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

