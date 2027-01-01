CC      = gcc
SAN     = -fsanitize=address,undefined
CFLAGS  = -Wall -Wextra -Wpedantic -MMD -MP -g -O0 $(SAN)
LDFLAGS = $(SAN) -lm

SRC_DIR   = src
BUILD_DIR = build
BIN_DIR   = bin

SRCS   = $(SRC_DIR)/main.c $(SRC_DIR)/screen.c $(SRC_DIR)/frame_io.c
OBJS   = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
DEPS   = $(OBJS:.o=.d)
TARGET = $(BIN_DIR)/ascii_display

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR) $(BUILD_DIR):
	mkdir -p $@

-include $(DEPS)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

