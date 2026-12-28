
CC        = gcc
C_FLAGS   = -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wformat=2
BUILD_DIR = out
SOURCES   = src/main.c src/crc.c src/xor.c
HEADERS   = $(wildcard src/*.h)

all: $(BUILD_DIR)/main

$(BUILD_DIR)/main: $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) -o $@ $(SOURCES) $(C_FLAGS)

$(BUILD_DIR):
	mkdir -p $@

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)/*
