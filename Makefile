# VM Agent Makefile

CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2
CFLAGS_DEBUG = -Wall -Wextra -Iinclude -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer
LDFLAGS = -lmicrohttpd -ljansson -lpthread
TARGET = vmagent
BUILD_DIR = build
SRC_DIR = src
TEST_DIR = tests

# Source files
SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/config.c \
          $(SRC_DIR)/auth.c \
          $(SRC_DIR)/utils.c \
          $(SRC_DIR)/ringbuf.c \
          $(SRC_DIR)/collector_system.c \
          $(SRC_DIR)/collector_processes.c \
          $(SRC_DIR)/http_server.c

OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Test sources
TEST_PARSERS = $(TEST_DIR)/test_parsers.c

.PHONY: all build debug test clean install run

# Default target
all: build

# Production build
build: $(BUILD_DIR)/$(TARGET)

$(BUILD_DIR)/$(TARGET): $(OBJECTS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete: $(BUILD_DIR)/$(TARGET)"

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Debug build with sanitizers
debug: CFLAGS = $(CFLAGS_DEBUG)
debug: clean $(BUILD_DIR)/$(TARGET)
	@echo "Debug build complete with ASAN/UBSAN"

# Build and run tests
test: $(BUILD_DIR)/test_parsers $(BUILD_DIR)/test_processes
	@echo "Running parser tests..."
	@$(BUILD_DIR)/test_parsers
	@echo "Running process collector tests..."
	@$(BUILD_DIR)/test_processes
	@echo "All tests passed"

$(BUILD_DIR)/test_parsers: $(TEST_PARSERS) $(SRC_DIR)/utils.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_processes: $(TEST_DIR)/test_processes.c $(SRC_DIR)/utils.c $(SRC_DIR)/collector_processes.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Install to system
install: build
	@echo "Installing vmagent..."
	install -m 755 $(BUILD_DIR)/$(TARGET) /usr/local/bin/$(TARGET)
	@mkdir -p /etc/vmagent
	@echo "Installation complete. Remember to:"
	@echo "  1. Generate token: sudo ./config/generate_token.sh"
	@echo "  2. Copy config: sudo cp etc/vmagent/config.yaml.example /etc/vmagent/config.yaml"
	@echo "  3. Install systemd service: sudo cp systemd/vmagent.service /etc/systemd/system/"

# Run in foreground (for testing)
run: build
	@echo "Running vmagent in foreground..."
	sudo $(BUILD_DIR)/$(TARGET)

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR)
	@echo "Clean complete"
