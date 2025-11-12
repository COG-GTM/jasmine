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

#define SRAM_SIZE 0x10000
#define DRAM_BASE 0x20000000
#define DRAM_SIZE 0x8000000

static UINT8 simulated_sram[SRAM_SIZE];
static UINT8 simulated_dram[0x100000];

static void reset_memory(void)
{
    memset(simulated_sram, 0, sizeof(simulated_sram));
    memset(simulated_dram, 0, sizeof(simulated_dram));
}

static UINT32 read_dram_32(UINT32 addr)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        if (offset + 4 <= sizeof(simulated_dram)) {
            return *(UINT32*)(&simulated_dram[offset]);
        }
    }
    return 0;
}

static UINT16 read_dram_16(UINT32 addr)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        UINT32 aligned_offset = offset & ~3;
        UINT32 byte_offset = offset % 4;
        if (aligned_offset + 4 <= sizeof(simulated_dram)) {
            UINT32 val = *(UINT32*)(&simulated_dram[aligned_offset]);
            return (UINT16)(val >> (byte_offset * 8));
        }
    }
    return 0;
}

static UINT8 read_dram_8(UINT32 addr)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        UINT32 aligned_offset = offset & ~3;
        UINT32 byte_offset = offset % 4;
        if (aligned_offset + 4 <= sizeof(simulated_dram)) {
            UINT32 val = *(UINT32*)(&simulated_dram[aligned_offset]);
            return (UINT8)(val >> (byte_offset * 8));
        }
    }
    return 0;
}

static void write_dram_32(UINT32 addr, UINT32 val)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        if (offset + 4 <= sizeof(simulated_dram)) {
            *(UINT32*)(&simulated_dram[offset]) = val;
        }
    }
}

static void write_dram_16(UINT32 addr, UINT16 val)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        UINT32 aligned_offset = offset & ~3;
        UINT32 byte_offset = offset % 4;
        if (aligned_offset + 4 <= sizeof(simulated_dram)) {
            UINT32 old_val = *(UINT32*)(&simulated_dram[aligned_offset]);
            UINT32 new_val = (old_val & ~(0xFFFF << (byte_offset * 8))) | (val << (byte_offset * 8));
            *(UINT32*)(&simulated_dram[aligned_offset]) = new_val;
        }
    }
}

static void write_dram_8(UINT32 addr, UINT8 val)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        UINT32 aligned_offset = offset & ~3;
        UINT32 byte_offset = offset % 4;
        if (aligned_offset + 4 <= sizeof(simulated_dram)) {
            UINT32 old_val = *(UINT32*)(&simulated_dram[aligned_offset]);
            UINT32 new_val = (old_val & ~(0xFF << (byte_offset * 8))) | (val << (byte_offset * 8));
            *(UINT32*)(&simulated_dram[aligned_offset]) = new_val;
        }
    }
}

static void set_bit_dram(UINT32 base_addr, UINT32 bit_offset)
{
    UINT32 addr = base_addr + bit_offset / 8;
    UINT32 aligned_addr = addr & 0xFFFFFFFC;
    UINT32 new_bit_offset = (base_addr * 8 + bit_offset) % 32;
    
    if (aligned_addr >= DRAM_BASE && aligned_addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = aligned_addr - DRAM_BASE;
        if (offset + 4 <= sizeof(simulated_dram)) {
            UINT32 val = *(UINT32*)(&simulated_dram[offset]);
            val |= (1 << new_bit_offset);
            *(UINT32*)(&simulated_dram[offset]) = val;
        }
    }
}

static void clr_bit_dram(UINT32 base_addr, UINT32 bit_offset)
{
    UINT32 addr = base_addr + bit_offset / 8;
    UINT32 aligned_addr = addr & 0xFFFFFFFC;
    UINT32 new_bit_offset = (base_addr * 8 + bit_offset) % 32;
    
    if (aligned_addr >= DRAM_BASE && aligned_addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = aligned_addr - DRAM_BASE;
        if (offset + 4 <= sizeof(simulated_dram)) {
            UINT32 val = *(UINT32*)(&simulated_dram[offset]);
            val &= ~(1 << new_bit_offset);
            *(UINT32*)(&simulated_dram[offset]) = val;
        }
    }
}

static BOOL32 tst_bit_dram(UINT32 base_addr, UINT32 bit_offset)
{
    UINT32 addr = base_addr + bit_offset / 8;
    UINT32 aligned_addr = addr & 0xFFFFFFFC;
    UINT32 new_bit_offset = (base_addr * 8 + bit_offset) % 32;
    
    if (aligned_addr >= DRAM_BASE && aligned_addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = aligned_addr - DRAM_BASE;
        if (offset + 4 <= sizeof(simulated_dram)) {
            UINT32 val = *(UINT32*)(&simulated_dram[offset]);
            return val & (1 << new_bit_offset);
        }
    }
    return 0;
}

#define set_bit_sram(BITMAP, OFFSET) *(((UINT8*)(BITMAP) + (OFFSET)/8)) |= 1 << ((OFFSET) % 8)
#define clr_bit_sram(BITMAP, OFFSET) *(((UINT8*)(BITMAP) + (OFFSET)/8)) &= ~(1 << ((OFFSET) % 8))
#define tst_bit_sram(BITMAP, OFFSET) ((*(((UINT8*)(BITMAP)) + (OFFSET)/8) & (1 << ((OFFSET) % 8))) != 0)

TEST_SUITE(mem_util)

TEST(read_write_dram_32) {
    reset_memory();
    UINT32 addr = DRAM_BASE + 0x100;
    UINT32 test_val = 0x12345678;
    
    write_dram_32(addr, test_val);
    UINT32 result = read_dram_32(addr);
    
    ASSERT_EQUAL(test_val, result);
} END_TEST()

TEST(read_write_dram_16) {
    reset_memory();
    UINT32 addr = DRAM_BASE + 0x100;
    UINT16 test_val = 0xABCD;
    
    write_dram_16(addr, test_val);
    UINT16 result = read_dram_16(addr);
    
    ASSERT_EQUAL(test_val, result);
} END_TEST()

TEST(read_write_dram_8) {
    reset_memory();
    UINT32 addr = DRAM_BASE + 0x100;
    UINT8 test_val = 0x42;
    
    write_dram_8(addr, test_val);
    UINT8 result = read_dram_8(addr);
    
    ASSERT_EQUAL(test_val, result);
} END_TEST()

TEST(write_multiple_bytes_same_word) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x100;
    
    write_dram_8(base_addr + 0, 0x11);
    write_dram_8(base_addr + 1, 0x22);
    write_dram_8(base_addr + 2, 0x33);
    write_dram_8(base_addr + 3, 0x44);
    
    ASSERT_EQUAL(0x11, read_dram_8(base_addr + 0));
    ASSERT_EQUAL(0x22, read_dram_8(base_addr + 1));
    ASSERT_EQUAL(0x33, read_dram_8(base_addr + 2));
    ASSERT_EQUAL(0x44, read_dram_8(base_addr + 3));
    
    UINT32 full_word = read_dram_32(base_addr);
    ASSERT_EQUAL(0x44332211, full_word);
} END_TEST()

TEST(set_bit_dram_basic) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x100;
    
    set_bit_dram(base_addr, 0);
    ASSERT_TRUE(tst_bit_dram(base_addr, 0));
    
    set_bit_dram(base_addr, 5);
    ASSERT_TRUE(tst_bit_dram(base_addr, 5));
    
    ASSERT_FALSE(tst_bit_dram(base_addr, 1));
    ASSERT_FALSE(tst_bit_dram(base_addr, 7));
} END_TEST()

TEST(clr_bit_dram_basic) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x100;
    
    write_dram_32(base_addr, 0xFFFFFFFF);
    
    clr_bit_dram(base_addr, 0);
    ASSERT_FALSE(tst_bit_dram(base_addr, 0));
    
    clr_bit_dram(base_addr, 5);
    ASSERT_FALSE(tst_bit_dram(base_addr, 5));
    
    ASSERT_TRUE(tst_bit_dram(base_addr, 1));
    ASSERT_TRUE(tst_bit_dram(base_addr, 7));
} END_TEST()

TEST(set_and_clear_multiple_bits) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x100;
    
    for (UINT32 i = 0; i < 32; i += 2) {
        set_bit_dram(base_addr, i);
    }
    
    for (UINT32 i = 0; i < 32; i++) {
        if (i % 2 == 0) {
            ASSERT_TRUE(tst_bit_dram(base_addr, i));
        } else {
            ASSERT_FALSE(tst_bit_dram(base_addr, i));
        }
    }
    
    for (UINT32 i = 0; i < 32; i += 2) {
        clr_bit_dram(base_addr, i);
    }
    
    for (UINT32 i = 0; i < 32; i++) {
        ASSERT_FALSE(tst_bit_dram(base_addr, i));
    }
} END_TEST()

TEST(set_bit_sram_basic) {
    reset_memory();
    UINT8 bitmap[16] = {0};
    
    set_bit_sram(bitmap, 0);
    ASSERT_TRUE(tst_bit_sram(bitmap, 0));
    
    set_bit_sram(bitmap, 7);
    ASSERT_TRUE(tst_bit_sram(bitmap, 7));
    
    set_bit_sram(bitmap, 15);
    ASSERT_TRUE(tst_bit_sram(bitmap, 15));
    
    ASSERT_FALSE(tst_bit_sram(bitmap, 1));
    ASSERT_FALSE(tst_bit_sram(bitmap, 8));
} END_TEST()

TEST(clr_bit_sram_basic) {
    reset_memory();
    UINT8 bitmap[16];
    memset(bitmap, 0xFF, sizeof(bitmap));
    
    clr_bit_sram(bitmap, 0);
    ASSERT_FALSE(tst_bit_sram(bitmap, 0));
    
    clr_bit_sram(bitmap, 7);
    ASSERT_FALSE(tst_bit_sram(bitmap, 7));
    
    ASSERT_TRUE(tst_bit_sram(bitmap, 1));
    ASSERT_TRUE(tst_bit_sram(bitmap, 8));
} END_TEST()

TEST(sram_bitmap_operations) {
    reset_memory();
    UINT8 bitmap[32] = {0};
    
    for (UINT32 i = 0; i < 256; i += 3) {
        set_bit_sram(bitmap, i);
    }
    
    for (UINT32 i = 0; i < 256; i++) {
        if (i % 3 == 0) {
            ASSERT_TRUE(tst_bit_sram(bitmap, i));
        } else {
            ASSERT_FALSE(tst_bit_sram(bitmap, i));
        }
    }
    
    for (UINT32 i = 0; i < 256; i += 3) {
        clr_bit_sram(bitmap, i);
    }
    
    for (UINT32 i = 0; i < 256; i++) {
        ASSERT_FALSE(tst_bit_sram(bitmap, i));
    }
} END_TEST()

TEST(dram_bit_operations_across_boundaries) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x100;
    
    for (UINT32 i = 0; i < 64; i++) {
        set_bit_dram(base_addr, i);
    }
    
    for (UINT32 i = 0; i < 64; i++) {
        ASSERT_TRUE(tst_bit_dram(base_addr, i));
    }
    
    UINT32 word1 = read_dram_32(base_addr);
    UINT32 word2 = read_dram_32(base_addr + 4);
    
    ASSERT_EQUAL(0xFFFFFFFF, word1);
    ASSERT_EQUAL(0xFFFFFFFF, word2);
} END_TEST()

TEST(mixed_read_write_operations) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x200;
    
    write_dram_32(base_addr, 0x12345678);
    write_dram_8(base_addr + 1, 0xAB);
    
    UINT32 result = read_dram_32(base_addr);
    ASSERT_EQUAL(0x1234AB78, result);
    
    ASSERT_EQUAL(0x78, read_dram_8(base_addr + 0));
    ASSERT_EQUAL(0xAB, read_dram_8(base_addr + 1));
    ASSERT_EQUAL(0x34, read_dram_8(base_addr + 2));
    ASSERT_EQUAL(0x12, read_dram_8(base_addr + 3));
} END_TEST()

TEST(sequential_memory_access) {
    reset_memory();
    UINT32 base_addr = DRAM_BASE + 0x1000;
    
    for (UINT32 i = 0; i < 100; i++) {
        write_dram_32(base_addr + i * 4, i * 0x11111111);
    }
    
    for (UINT32 i = 0; i < 100; i++) {
        UINT32 result = read_dram_32(base_addr + i * 4);
        ASSERT_EQUAL(i * 0x11111111, result);
    }
} END_TEST()

END_TEST_SUITE()
