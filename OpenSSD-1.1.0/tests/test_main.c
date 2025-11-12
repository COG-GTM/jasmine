#include "test_framework.h"
#include <stdio.h>
#include <stdlib.h>

extern void test_suite_shashtbl(void);
extern void test_suite_mem_util(void);
extern void test_suite_ftl_helpers(void);

int main(int argc, char* argv[])
{
    init_test_framework();
    
    RUN_TEST_SUITE(shashtbl);
    RUN_TEST_SUITE(mem_util);
    RUN_TEST_SUITE(ftl_helpers);
    
    print_test_summary();
    
    return (g_test_stats.failed == 0) ? 0 : 1;
}
