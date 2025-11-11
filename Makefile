TARGET = main


SRC_DIR = src
BUILD_DIR = build

SRC = $(SRC_DIR)/main.c $(SRC_DIR)/atlas.c $(SRC_DIR)/bfs.c

CC = gcc
EMCC = emcc

CFLAGS = -Wall -Wextra -O2 -fsanitize=address,undefined -fno-omit-frame-pointer
LDFLAGS = `sdl2-config --cflags --libs` -lSDL2_ttf

all: native

native: $(BUILD_DIR)/$(TARGET)

$(BUILD_DIR)/$(TARGET): $(SRC)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(SRC) -o $@ $(CFLAGS) $(LDFLAGS)
	@echo "GCC compilation complete : $(BUILD_DIR)/$(TARGET)"

wasm: $(BUILD_DIR)/$(TARGET).html

$(BUILD_DIR)/$(TARGET).html: $(SRC)
	@mkdir -p $(BUILD_DIR)
	$(EMCC) $(SRC) -o $@ -O2 -s USE_SDL=2
	@echo "EMScripten WebAssembly compilation complete : $(BUILD_DIR)/$(TARGET).html"

build_atlas: $(BUILD_DIR)/atlas

$(BUILD_DIR)/atlas: atlas.c
	@mkdir -p $(BUILD_DIR)
	$(CC) atlas.c -o $@ $(CFLAGS) $(LDFLAGS)
	@echo "GCC atlas compilation complete : $(BUILD_DIR)/atlas"

clean:
	rm -rf $(BUILD_DIR)
	@echo "clean"

run: native
	./$(BUILD_DIR)/$(TARGET)

serve: wasm
	emrun --no_browser --port 8080 $(BUILD_DIR)

ra: build_atlas
	./$(BUILD_DIR)/atlas

.PHONY: all native wasm clean run serve atlas

