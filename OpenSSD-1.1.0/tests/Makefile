CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -I. -O2
LDFLAGS = 

TEST_SRCS = test_main.c test_framework.c test_shashtbl.c test_mem_util.c test_ftl_helpers.c
TEST_OBJS = $(TEST_SRCS:.c=.o)
TEST_TARGET = run_tests

.PHONY: all clean test

all: $(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c test_framework.h
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TEST_OBJS) $(TEST_TARGET)

help:
	@echo "Jasmine Firmware Unit Tests"
	@echo ""
	@echo "Available targets:"
	@echo "  all     - Build the test suite (default)"
	@echo "  test    - Build and run all tests"
	@echo "  clean   - Remove build artifacts"
	@echo "  help    - Show this help message"
	@echo ""
	@echo "Usage:"
	@echo "  make        # Build tests"
	@echo "  make test   # Build and run tests"
	@echo "  make clean  # Clean build artifacts"
