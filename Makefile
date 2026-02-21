CC := gcc
CFLAGS := -std=c11 -pedantic -Wall -Wextra -D_GNU_SOURCE
CFLAGS_DEBUG := $(CFLAGS) -g -ggdb
CFLAGS_RELEASE := $(CFLAGS) -O2 -Werror

SRC_DIR := src
BUILD_DIR := build
DEBUG_DIR := $(BUILD_DIR)/debug
RELEASE_DIR := $(BUILD_DIR)/release
TARGET := dirwalk

SRC_FILES := $(wildcard $(SRC_DIR)/*.c)
OBJ_DEBUG := $(patsubst $(SRC_DIR)/%.c,$(DEBUG_DIR)/%.o,$(SRC_FILES))
OBJ_RELEASE := $(patsubst $(SRC_DIR)/%.c,$(RELEASE_DIR)/%.o,$(SRC_FILES))

.PHONY: all debug release clean setup

all: setup debug release

setup:
	@echo "Создание директорий..."
	mkdir -p $(DEBUG_DIR) $(RELEASE_DIR)
	@echo "Готово!"

debug: $(DEBUG_DIR)/$(TARGET)

$(DEBUG_DIR)/$(TARGET): $(OBJ_DEBUG)
	@echo "Сборка DEBUG..."
	$(CC) -o $@ $^
	@echo "Debug сборка завершена!"

$(DEBUG_DIR)/%.o: $(SRC_DIR)/%.c | $(DEBUG_DIR)
	$(CC) $(CFLAGS_DEBUG) -c $< -o $@

release: $(RELEASE_DIR)/$(TARGET)

$(RELEASE_DIR)/$(TARGET): $(OBJ_RELEASE)
	@echo "Сборка RELEASE..."
	$(CC) -o $@ $^
	@echo "Release сборка завершена!"

$(RELEASE_DIR)/%.o: $(SRC_DIR)/%.c | $(RELEASE_DIR)
	$(CC) $(CFLAGS_RELEASE) -c $< -o $@

clean:
	@echo "Очистка файлов..."
	rm -rf $(BUILD_DIR)
	@echo "Файлы удалены!"
