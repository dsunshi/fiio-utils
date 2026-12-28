
CC        = gcc
C_FLAGS   = -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wformat=2
BUILD_DIR = out

$(BUILD_DIR)/main: src/main.c
	$(CC) -o $@ $< $(C_FLAGS) 

$(BUILD_DIR):
	mkdir -p $@

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)/*
