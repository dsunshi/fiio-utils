
CC        = gcc
C_FLAGS   = -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wformat=2
BUILD_DIR = out

all: $(BUILD_DIR)/main

$(BUILD_DIR)/main: src/main.c src/crc.c src/xor.c| $(BUILD_DIR)
	$(CC) -o $@ $^ $(C_FLAGS) 

$(BUILD_DIR):
	mkdir -p $@

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)/*
