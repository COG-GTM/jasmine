#include "test_framework.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t UINT32;
typedef uint16_t UINT16;
typedef uint8_t UINT8;
typedef int BOOL32;

#define TRUE 1
#define FALSE 0

#define SECTORS_PER_PAGE 8
#define PAGES_PER_BLK 64
#define NUM_BANKS 4
#define VBLKS_PER_BANK 2048

static UINT32 get_physical_address(UINT32 bank, UINT32 block, UINT32 page)
{
    return (bank * VBLKS_PER_BANK * PAGES_PER_BLK) + (block * PAGES_PER_BLK) + page;
}

static UINT32 get_bank_from_vpn(UINT32 vpn)
{
    UINT32 pages_per_bank = VBLKS_PER_BANK * PAGES_PER_BLK;
    return vpn / pages_per_bank;
}

static UINT32 get_block_from_vpn(UINT32 vpn)
{
    UINT32 pages_per_bank = VBLKS_PER_BANK * PAGES_PER_BLK;
    UINT32 page_in_bank = vpn % pages_per_bank;
    return page_in_bank / PAGES_PER_BLK;
}

static UINT32 get_page_from_vpn(UINT32 vpn)
{
    return vpn % PAGES_PER_BLK;
}

static UINT32 lba_to_lpn(UINT32 lba)
{
    return lba / SECTORS_PER_PAGE;
}

static UINT32 lpn_to_lba(UINT32 lpn)
{
    return lpn * SECTORS_PER_PAGE;
}

static UINT32 get_sector_offset(UINT32 lba)
{
    return lba % SECTORS_PER_PAGE;
}

static BOOL32 is_bad_block(UINT32 bank, UINT32 block, UINT8* bad_block_bitmap)
{
    UINT32 bit_offset = bank * VBLKS_PER_BANK + block;
    UINT32 byte_offset = bit_offset / 8;
    UINT32 bit_in_byte = bit_offset % 8;
    return (bad_block_bitmap[byte_offset] & (1 << bit_in_byte)) != 0;
}

static void mark_bad_block(UINT32 bank, UINT32 block, UINT8* bad_block_bitmap)
{
    UINT32 bit_offset = bank * VBLKS_PER_BANK + block;
    UINT32 byte_offset = bit_offset / 8;
    UINT32 bit_in_byte = bit_offset % 8;
    bad_block_bitmap[byte_offset] |= (1 << bit_in_byte);
}

static UINT32 count_valid_pages(UINT16* vcount_array, UINT32 num_blocks)
{
    UINT32 total = 0;
    for (UINT32 i = 0; i < num_blocks; i++) {
        total += vcount_array[i];
    }
    return total;
}

static UINT32 find_min_vcount_block(UINT16* vcount_array, UINT32 num_blocks, UINT8* bad_block_bitmap)
{
    UINT32 min_block = 0;
    UINT16 min_vcount = 0xFFFF;
    
    for (UINT32 i = 0; i < num_blocks; i++) {
        if (!is_bad_block(0, i, bad_block_bitmap) && vcount_array[i] < min_vcount) {
            min_vcount = vcount_array[i];
            min_block = i;
        }
    }
    
    return min_block;
}

TEST_SUITE(ftl_helpers)

TEST(physical_address_calculation) {
    UINT32 bank = 1;
    UINT32 block = 10;
    UINT32 page = 5;
    
    UINT32 addr = get_physical_address(bank, block, page);
    UINT32 expected = (1 * VBLKS_PER_BANK * PAGES_PER_BLK) + (10 * PAGES_PER_BLK) + 5;
    
    ASSERT_EQUAL(expected, addr);
} END_TEST()

TEST(vpn_to_bank_conversion) {
    UINT32 vpn = VBLKS_PER_BANK * PAGES_PER_BLK + 100;
    UINT32 bank = get_bank_from_vpn(vpn);
    
    ASSERT_EQUAL(1, bank);
} END_TEST()

TEST(vpn_to_block_conversion) {
    UINT32 vpn = 10 * PAGES_PER_BLK + 5;
    UINT32 block = get_block_from_vpn(vpn);
    
    ASSERT_EQUAL(10, block);
} END_TEST()

TEST(vpn_to_page_conversion) {
    UINT32 vpn = 10 * PAGES_PER_BLK + 5;
    UINT32 page = get_page_from_vpn(vpn);
    
    ASSERT_EQUAL(5, page);
} END_TEST()

TEST(lba_to_lpn_conversion) {
    UINT32 lba = 100;
    UINT32 lpn = lba_to_lpn(lba);
    UINT32 expected = 100 / SECTORS_PER_PAGE;
    
    ASSERT_EQUAL(expected, lpn);
} END_TEST()

TEST(lpn_to_lba_conversion) {
    UINT32 lpn = 10;
    UINT32 lba = lpn_to_lba(lpn);
    UINT32 expected = 10 * SECTORS_PER_PAGE;
    
    ASSERT_EQUAL(expected, lba);
} END_TEST()

TEST(sector_offset_calculation) {
    UINT32 lba = 13;
    UINT32 offset = get_sector_offset(lba);
    UINT32 expected = 13 % SECTORS_PER_PAGE;
    
    ASSERT_EQUAL(expected, offset);
} END_TEST()

TEST(lba_lpn_roundtrip) {
    for (UINT32 lpn = 0; lpn < 100; lpn++) {
        UINT32 lba = lpn_to_lba(lpn);
        UINT32 result_lpn = lba_to_lpn(lba);
        ASSERT_EQUAL(lpn, result_lpn);
    }
} END_TEST()

TEST(bad_block_marking) {
    UINT8 bad_block_bitmap[NUM_BANKS * VBLKS_PER_BANK / 8] = {0};
    
    UINT32 bank = 0;
    UINT32 block = 10;
    
    ASSERT_FALSE(is_bad_block(bank, block, bad_block_bitmap));
    
    mark_bad_block(bank, block, bad_block_bitmap);
    
    ASSERT_TRUE(is_bad_block(bank, block, bad_block_bitmap));
} END_TEST()

TEST(multiple_bad_blocks) {
    UINT8 bad_block_bitmap[NUM_BANKS * VBLKS_PER_BANK / 8] = {0};
    
    mark_bad_block(0, 5, bad_block_bitmap);
    mark_bad_block(1, 10, bad_block_bitmap);
    mark_bad_block(2, 15, bad_block_bitmap);
    
    ASSERT_TRUE(is_bad_block(0, 5, bad_block_bitmap));
    ASSERT_TRUE(is_bad_block(1, 10, bad_block_bitmap));
    ASSERT_TRUE(is_bad_block(2, 15, bad_block_bitmap));
    
    ASSERT_FALSE(is_bad_block(0, 6, bad_block_bitmap));
    ASSERT_FALSE(is_bad_block(1, 11, bad_block_bitmap));
    ASSERT_FALSE(is_bad_block(2, 16, bad_block_bitmap));
} END_TEST()

TEST(count_valid_pages_empty) {
    UINT16 vcount_array[100] = {0};
    UINT32 total = count_valid_pages(vcount_array, 100);
    
    ASSERT_EQUAL(0, total);
} END_TEST()

TEST(count_valid_pages_full) {
    UINT16 vcount_array[100];
    for (UINT32 i = 0; i < 100; i++) {
        vcount_array[i] = PAGES_PER_BLK;
    }
    
    UINT32 total = count_valid_pages(vcount_array, 100);
    ASSERT_EQUAL(100 * PAGES_PER_BLK, total);
} END_TEST()

TEST(count_valid_pages_mixed) {
    UINT16 vcount_array[10] = {0, 5, 10, 15, 20, 25, 30, 35, 40, 45};
    UINT32 total = count_valid_pages(vcount_array, 10);
    UINT32 expected = 0 + 5 + 10 + 15 + 20 + 25 + 30 + 35 + 40 + 45;
    
    ASSERT_EQUAL(expected, total);
} END_TEST()

TEST(find_min_vcount_block_basic) {
    UINT16 vcount_array[10] = {10, 5, 20, 3, 15, 8, 12, 25, 7, 18};
    UINT8 bad_block_bitmap[NUM_BANKS * VBLKS_PER_BANK / 8] = {0};
    
    UINT32 min_block = find_min_vcount_block(vcount_array, 10, bad_block_bitmap);
    
    ASSERT_EQUAL(3, min_block);
} END_TEST()

TEST(find_min_vcount_block_skip_bad) {
    UINT16 vcount_array[10] = {10, 5, 20, 3, 15, 8, 12, 25, 7, 18};
    UINT8 bad_block_bitmap[NUM_BANKS * VBLKS_PER_BANK / 8] = {0};
    
    mark_bad_block(0, 3, bad_block_bitmap);
    
    UINT32 min_block = find_min_vcount_block(vcount_array, 10, bad_block_bitmap);
    
    ASSERT_EQUAL(1, min_block);
} END_TEST()

TEST(address_decomposition_roundtrip) {
    for (UINT32 bank = 0; bank < NUM_BANKS; bank++) {
        for (UINT32 block = 0; block < 10; block++) {
            for (UINT32 page = 0; page < PAGES_PER_BLK; page++) {
                UINT32 vpn = get_physical_address(bank, block, page);
                
                UINT32 result_bank = get_bank_from_vpn(vpn);
                UINT32 result_block = get_block_from_vpn(vpn);
                UINT32 result_page = get_page_from_vpn(vpn);
                
                ASSERT_EQUAL(bank, result_bank);
                ASSERT_EQUAL(block, result_block);
                ASSERT_EQUAL(page, result_page);
            }
        }
    }
} END_TEST()

TEST(sector_offset_boundary_cases) {
    ASSERT_EQUAL(0, get_sector_offset(0));
    ASSERT_EQUAL(0, get_sector_offset(SECTORS_PER_PAGE));
    ASSERT_EQUAL(0, get_sector_offset(SECTORS_PER_PAGE * 2));
    
    ASSERT_EQUAL(SECTORS_PER_PAGE - 1, get_sector_offset(SECTORS_PER_PAGE - 1));
    ASSERT_EQUAL(SECTORS_PER_PAGE - 1, get_sector_offset(SECTORS_PER_PAGE * 2 - 1));
} END_TEST()

END_TEST_SUITE()
