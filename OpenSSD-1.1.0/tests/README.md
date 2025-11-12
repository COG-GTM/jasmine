# Jasmine Firmware Unit Tests

This directory contains comprehensive unit tests for the Jasmine OpenSSD firmware project.

## Overview

The test suite provides unit tests for core firmware components including:

- **Hash Table (shashtbl)**: Tests for the static hash table implementation used by the FASTer FTL
- **Memory Utilities (mem_util)**: Tests for DRAM/SRAM read/write operations and bit manipulation
- **FTL Helpers**: Tests for address translation, LBA/LPN conversion, and bad block management

## Building and Running Tests

### Prerequisites

- GCC compiler (gcc)
- Make build system

### Build Commands

```bash
# Build the test suite
make

# Build and run all tests
make test

# Clean build artifacts
make clean

# Show help
make help
```

## Test Framework

The test suite uses a lightweight custom testing framework designed specifically for embedded firmware testing. The framework provides:

- **Test Suites**: Logical grouping of related tests
- **Assertions**: Multiple assertion types (ASSERT_EQUAL, ASSERT_TRUE, ASSERT_FALSE, etc.)
- **Test Statistics**: Automatic tracking of passed/failed tests
- **Clear Output**: Easy-to-read test results with detailed failure information

### Writing New Tests

To add new tests:

1. Create a new test file (e.g., `test_mycomponent.c`)
2. Include the test framework header: `#include "test_framework.h"`
3. Define your test suite:

```c
TEST_SUITE(mycomponent)

TEST(my_first_test) {
    // Test code here
    ASSERT_EQUAL(expected, actual);
} END_TEST()

TEST(my_second_test) {
    // More test code
    ASSERT_TRUE(condition);
} END_TEST()

END_TEST_SUITE()
```

4. Add the test file to the Makefile's `TEST_SRCS` variable
5. Declare and call the test suite in `test_main.c`:

```c
extern void test_suite_mycomponent(void);

int main(int argc, char* argv[]) {
    init_test_framework();
    RUN_TEST_SUITE(mycomponent);
    print_test_summary();
    return (g_test_stats.failed == 0) ? 0 : 1;
}
```

## Test Coverage

### Hash Table Tests (test_shashtbl.c)

- Initialization and cleanup
- Single and multiple element insertion
- Multi-bank operations
- Key lookup and retrieval
- Element removal and reinsertion
- Element updates
- Hash collision handling
- Free node pool reuse
- Stress testing with many insertions

### Memory Utility Tests (test_mem_util.c)

- 32-bit, 16-bit, and 8-bit DRAM read/write operations
- Multiple byte writes within the same word
- Bit set/clear/test operations for DRAM
- Bit set/clear/test operations for SRAM
- Bitmap operations across word boundaries
- Mixed read/write operations
- Sequential memory access patterns

### FTL Helper Tests (test_ftl_helpers.c)

- Physical address calculation
- VPN to bank/block/page conversion
- LBA to LPN conversion and vice versa
- Sector offset calculation
- Bad block marking and detection
- Valid page counting
- Minimum vcount block finding (for garbage collection)
- Address decomposition roundtrip verification

## Design Considerations

### Simulated Memory

Since the tests run on a host system (x86) rather than the target ARM7TDMI-S hardware, the tests use simulated memory regions:

- **Simulated DRAM**: Array-based simulation of DRAM operations
- **Simulated SRAM**: Array-based simulation of SRAM operations

This allows testing the logic of memory operations without requiring actual hardware.

### Hardware Independence

The tests focus on algorithmic correctness and data structure operations that can be verified without hardware:

- Hash table operations
- Address translation logic
- Bit manipulation
- Memory access patterns

Tests that require actual flash hardware (e.g., NAND operations) are not included in this unit test suite but should be tested on actual hardware or in integration tests.

## Continuous Integration

These tests can be integrated into a CI/CD pipeline:

```bash
cd tests
make clean
make test
```

The test runner returns exit code 0 on success and 1 on failure, making it suitable for automated testing.

## Future Enhancements

Potential areas for test expansion:

- Additional FTL algorithm tests (greedy, DAC, FASTer specific logic)
- SATA command parsing tests
- More comprehensive edge case testing
- Performance benchmarking
- Code coverage analysis

## License

These tests are part of the Jasmine OpenSSD project and are licensed under GPL v3, consistent with the main project license.
