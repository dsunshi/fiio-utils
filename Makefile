
CC          = gcc
C_FLAGS     = -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wformat=2
BUILD_DIR   = out
SOURCES     = src/main.c src/crc.c src/xor.c
HEADERS     = $(wildcard src/*.h)
PRJ_NAME    = fiio-util
INSTALL_DIR = /usr/local/bin
TARGET      = $(BUILD_DIR)/$(PRJ_NAME)

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) -o $@ $(SOURCES) $(C_FLAGS)

$(BUILD_DIR):
	mkdir -p $@

install: all
	install $(TARGET) $(INSTALL_DIR)

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)/*

.PHONY: uninstall
uninstall:
	rm -rf $(INSTALL_DIR)/$(PRJ_NAME)
