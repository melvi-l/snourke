TARGET      := main
SRC_DIR     := src
BUILD_DIR   := build

SRC         := $(shell find $(SRC_DIR) -name '*.c')
SRC         += main.c

OBJ         := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRC))

CC          := gcc

CFLAGS      := -Wall -Wextra -O2 \
               -fsanitize=address,undefined \
               -fno-omit-frame-pointer

LDFLAGS     := $(shell sdl2-config --cflags --libs) -lSDL2_ttf

all: native

native: $(BUILD_DIR)/$(TARGET)
	@echo "Build complete: $@"

$(BUILD_DIR)/$(TARGET): $(OBJ)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(OBJ) -o $@ $(CFLAGS) $(LDFLAGS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)
	@echo "Clean complete"

run: native
	./$(BUILD_DIR)/$(TARGET)

.PHONY: all native clean run

