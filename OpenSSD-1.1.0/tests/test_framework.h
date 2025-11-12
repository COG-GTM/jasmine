#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int total;
    int passed;
    int failed;
    const char* current_suite;
} TestStats;

extern TestStats g_test_stats;

#define TEST_SUITE(name) \
    void test_suite_##name(void); \
    void test_suite_##name(void) { \
        g_test_stats.current_suite = #name; \
        printf("\n=== Running Test Suite: %s ===\n", #name);

#define END_TEST_SUITE() \
    }

#define TEST(name) \
    do { \
        printf("  Running test: %s ... ", #name); \
        g_test_stats.total++; \
        int test_passed = 1;

#define END_TEST() \
        if (test_passed) { \
            printf("PASSED\n"); \
            g_test_stats.passed++; \
        } \
    } while(0);

#define ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            printf("\n    FAILED: %s:%d - Expected true but got false\n", __FILE__, __LINE__); \
            printf("    Condition: %s\n", #condition); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_FALSE(condition) \
    do { \
        if (condition) { \
            printf("\n    FAILED: %s:%d - Expected false but got true\n", __FILE__, __LINE__); \
            printf("    Condition: %s\n", #condition); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_EQUAL(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            printf("\n    FAILED: %s:%d - Expected %d but got %d\n", __FILE__, __LINE__, (int)(expected), (int)(actual)); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_NOT_EQUAL(expected, actual) \
    do { \
        if ((expected) == (actual)) { \
            printf("\n    FAILED: %s:%d - Expected values to be different but both are %d\n", __FILE__, __LINE__, (int)(expected)); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_NULL(ptr) \
    do { \
        if ((ptr) != NULL) { \
            printf("\n    FAILED: %s:%d - Expected NULL but got %p\n", __FILE__, __LINE__, (void*)(ptr)); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_NOT_NULL(ptr) \
    do { \
        if ((ptr) == NULL) { \
            printf("\n    FAILED: %s:%d - Expected non-NULL pointer\n", __FILE__, __LINE__); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_STR_EQUAL(expected, actual) \
    do { \
        if (strcmp((expected), (actual)) != 0) { \
            printf("\n    FAILED: %s:%d - Expected \"%s\" but got \"%s\"\n", __FILE__, __LINE__, (expected), (actual)); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define ASSERT_MEM_EQUAL(expected, actual, size) \
    do { \
        if (memcmp((expected), (actual), (size)) != 0) { \
            printf("\n    FAILED: %s:%d - Memory contents differ\n", __FILE__, __LINE__); \
            g_test_stats.failed++; \
            test_passed = 0; \
        } \
    } while(0)

#define RUN_TEST_SUITE(name) \
    do { \
        test_suite_##name(); \
    } while(0)

void init_test_framework(void);
void print_test_summary(void);

#endif
