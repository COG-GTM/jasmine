#include "test_framework.h"

TestStats g_test_stats = {0, 0, 0, NULL};

void init_test_framework(void)
{
    g_test_stats.total = 0;
    g_test_stats.passed = 0;
    g_test_stats.failed = 0;
    g_test_stats.current_suite = NULL;
    printf("\n========================================\n");
    printf("  Jasmine Firmware Unit Test Suite\n");
    printf("========================================\n");
}

void print_test_summary(void)
{
    printf("\n========================================\n");
    printf("  Test Summary\n");
    printf("========================================\n");
    printf("  Total tests:  %d\n", g_test_stats.total);
    printf("  Passed:       %d\n", g_test_stats.passed);
    printf("  Failed:       %d\n", g_test_stats.failed);
    printf("========================================\n");
    
    if (g_test_stats.failed == 0) {
        printf("\n✓ All tests passed!\n\n");
    } else {
        printf("\n✗ Some tests failed!\n\n");
    }
}
