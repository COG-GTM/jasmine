#include "test_framework.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef uint32_t UINT32;
typedef uint8_t UINT8;
typedef int BOOL32;

#define TRUE 1
#define FALSE 0
#define NULL ((void*)0)
#define INVALID 0xFFFFFFFF

#define NUM_BANKS 4
#define LOG_BLK_PER_BANK 8
#define ISOL_BLK_PER_BANK 2
#define PAGES_PER_BLK 64
#define PAGES_PER_BANK (PAGES_PER_BLK * 256)
#define HASH_BUCKET_SIZE 1024

#define DRAM_BASE 0x20000000
#define HASH_NODE_ADDR (DRAM_BASE + 0x100000)
#define HASH_BUCKET_ADDR (DRAM_BASE + 0x200000)
#define HASH_NODE_BYTES (NUM_BANKS * (LOG_BLK_PER_BANK + ISOL_BLK_PER_BANK) * PAGES_PER_BLK * 12)
#define HASH_BUCKET_BYTES (NUM_BANKS * HASH_BUCKET_SIZE * 4)

typedef struct _hashnode {
    UINT32 key;
    UINT32 data;
    struct _hashnode* next;
} hashnode;
typedef hashnode* hashnode_ptr;

typedef struct _shashtbl {
    UINT32 num_elmts;
    hashnode_ptr free_node_pool;
} SHASHTBL;

SHASHTBL g_shashtbl[NUM_BANKS];

static UINT8 simulated_dram[0x400000];

static UINT32 hashfunc_RJ(UINT32 const key)
{
    UINT32 hash = key;
    hash = (hash + 0x7ed55d16) + (hash << 12);
    hash = (hash ^ 0xc761c23c) ^ (hash >> 19);
    hash = (hash + 0x165667b1) + (hash << 5);
    hash = (hash + 0xd3a2646c) ^ (hash << 9);
    hash = (hash + 0xfd7046c5) + (hash << 3);
    hash = (hash ^ 0xb55a4f09) ^ (hash >> 16);
    return hash;
}

static UINT32 read_dram_32(UINT32 addr)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        return *(UINT32*)(&simulated_dram[offset]);
    }
    return 0;
}

static void write_dram_32(UINT32 addr, UINT32 val)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        *(UINT32*)(&simulated_dram[offset]) = val;
    }
}

static void mem_set_dram(UINT32 addr, UINT32 val, UINT32 num_bytes)
{
    if (addr >= DRAM_BASE && addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = addr - DRAM_BASE;
        for (UINT32 i = 0; i < num_bytes; i += 4) {
            if (offset + i + 4 <= sizeof(simulated_dram)) {
                *(UINT32*)(&simulated_dram[offset + i]) = val;
            }
        }
    }
}

static void mem_copy(void* dst, const void* src, UINT32 num_bytes)
{
    UINT32 dst_addr = (UINT32)(uintptr_t)dst;
    UINT32 src_addr = (UINT32)(uintptr_t)src;
    
    if (dst_addr >= DRAM_BASE && dst_addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 offset = dst_addr - DRAM_BASE;
        if (src_addr >= DRAM_BASE && src_addr < DRAM_BASE + sizeof(simulated_dram)) {
            UINT32 src_offset = src_addr - DRAM_BASE;
            memcpy(&simulated_dram[offset], &simulated_dram[src_offset], num_bytes);
        } else {
            memcpy(&simulated_dram[offset], src, num_bytes);
        }
    } else if (src_addr >= DRAM_BASE && src_addr < DRAM_BASE + sizeof(simulated_dram)) {
        UINT32 src_offset = src_addr - DRAM_BASE;
        memcpy(dst, &simulated_dram[src_offset], num_bytes);
    } else {
        memcpy(dst, src, num_bytes);
    }
}

void shashtbl_init(void)
{
    for (UINT32 bank = 0; bank < NUM_BANKS; bank++) {
        g_shashtbl[bank].num_elmts = 0;
        g_shashtbl[bank].free_node_pool = NULL;
    }
    mem_set_dram(HASH_NODE_ADDR, 0, HASH_NODE_BYTES);
    mem_set_dram(HASH_BUCKET_ADDR, 0, HASH_BUCKET_BYTES);
}

void shashtbl_insert(UINT32 const bank, UINT32 const key, UINT32 const data)
{
    hashnode_ptr new_node;
    UINT32 node_idx = g_shashtbl[bank].num_elmts;
    UINT32 hash_val = hashfunc_RJ(key) % HASH_BUCKET_SIZE;

    if (g_shashtbl[bank].free_node_pool == NULL) {
        new_node = (hashnode_ptr)(HASH_NODE_ADDR + ((bank * (LOG_BLK_PER_BANK + ISOL_BLK_PER_BANK) * PAGES_PER_BLK) + node_idx) * sizeof(hashnode));
        g_shashtbl[bank].num_elmts++;
    } else {
        new_node = g_shashtbl[bank].free_node_pool;
        g_shashtbl[bank].free_node_pool = (hashnode_ptr)read_dram_32((UINT32)&new_node->next);
    }

    hashnode_ptr tnodeptr = (hashnode_ptr)read_dram_32(HASH_BUCKET_ADDR + ((bank * HASH_BUCKET_SIZE) + hash_val) * sizeof(hashnode_ptr));
    hashnode temp_node = {key, data, tnodeptr};

    mem_copy((void*)new_node, &temp_node, sizeof(hashnode));
    write_dram_32(HASH_BUCKET_ADDR + (((bank * HASH_BUCKET_SIZE) + hash_val) * sizeof(hashnode_ptr)), (UINT32)new_node);
}

UINT32 shashtbl_get(UINT32 const bank, UINT32 const key)
{
    hashnode_ptr node;
    UINT32 hash_val;

    hash_val = hashfunc_RJ(key) % HASH_BUCKET_SIZE;
    node = (hashnode_ptr)read_dram_32(HASH_BUCKET_ADDR + ((bank * HASH_BUCKET_SIZE + hash_val) * sizeof(hashnode_ptr)));

    while(node) {
        if(read_dram_32((UINT32)node) == key) {
            return read_dram_32((UINT32)&node->data);
        }
        node = (hashnode_ptr)read_dram_32((UINT32)&node->next);
    }
    return INVALID;
}

void shashtbl_remove(UINT32 const bank, UINT32 const key)
{
    hashnode_ptr node;
    hashnode_ptr prevnode = NULL;
    UINT32 hash_val;

    hash_val = hashfunc_RJ(key) % HASH_BUCKET_SIZE;
    node = (hashnode_ptr)read_dram_32(HASH_BUCKET_ADDR + ((bank * HASH_BUCKET_SIZE + hash_val) * sizeof(hashnode_ptr)));

    while(node) {
        if(read_dram_32((UINT32)node) == key) {
            if(prevnode) {
                write_dram_32((UINT32)&prevnode->next, read_dram_32((UINT32)&node->next));
            } else {
                hashnode_ptr tnode = (hashnode_ptr)read_dram_32((UINT32)&node->next);
                write_dram_32(HASH_BUCKET_ADDR + ((bank * HASH_BUCKET_SIZE + hash_val) * sizeof(hashnode_ptr)), (UINT32)tnode);
            }
            write_dram_32((UINT32)&node->next, (UINT32)g_shashtbl[bank].free_node_pool);
            g_shashtbl[bank].free_node_pool = node;
            return;
        }
        prevnode = node;
        node = (hashnode_ptr)read_dram_32((UINT32)&node->next);
    }
}

void shashtbl_update(UINT32 const bank, UINT32 const key, UINT32 const new_val)
{
    hashnode_ptr node;
    UINT32 hash_val;

    hash_val = hashfunc_RJ(key) % HASH_BUCKET_SIZE;
    node = (hashnode_ptr)read_dram_32(HASH_BUCKET_ADDR + ((bank * HASH_BUCKET_SIZE + hash_val) * sizeof(hashnode_ptr)));

    while(node) {
        if(read_dram_32((UINT32)node) == key) {
            write_dram_32((UINT32)&node->data, new_val);
            break;
        }
        node = (hashnode_ptr)read_dram_32((UINT32)&node->next);
    }
}

TEST_SUITE(shashtbl)

TEST(init_clears_all_banks) {
    shashtbl_init();
    for (UINT32 bank = 0; bank < NUM_BANKS; bank++) {
        ASSERT_EQUAL(0, g_shashtbl[bank].num_elmts);
        ASSERT_NULL(g_shashtbl[bank].free_node_pool);
    }
} END_TEST()

TEST(insert_single_element) {
    shashtbl_init();
    UINT32 bank = 0;
    UINT32 key = 100;
    UINT32 data = 200;
    
    shashtbl_insert(bank, key, data);
    ASSERT_EQUAL(1, g_shashtbl[bank].num_elmts);
    
    UINT32 result = shashtbl_get(bank, key);
    ASSERT_EQUAL(data, result);
} END_TEST()

TEST(insert_multiple_elements_same_bank) {
    shashtbl_init();
    UINT32 bank = 0;
    
    for (UINT32 i = 0; i < 10; i++) {
        shashtbl_insert(bank, i * 100, i * 200);
    }
    
    ASSERT_EQUAL(10, g_shashtbl[bank].num_elmts);
    
    for (UINT32 i = 0; i < 10; i++) {
        UINT32 result = shashtbl_get(bank, i * 100);
        ASSERT_EQUAL(i * 200, result);
    }
} END_TEST()

TEST(insert_multiple_banks) {
    shashtbl_init();
    
    for (UINT32 bank = 0; bank < NUM_BANKS; bank++) {
        for (UINT32 i = 0; i < 5; i++) {
            shashtbl_insert(bank, bank * 1000 + i, bank * 2000 + i);
        }
    }
    
    for (UINT32 bank = 0; bank < NUM_BANKS; bank++) {
        ASSERT_EQUAL(5, g_shashtbl[bank].num_elmts);
        for (UINT32 i = 0; i < 5; i++) {
            UINT32 result = shashtbl_get(bank, bank * 1000 + i);
            ASSERT_EQUAL(bank * 2000 + i, result);
        }
    }
} END_TEST()

TEST(get_nonexistent_key_returns_invalid) {
    shashtbl_init();
    UINT32 bank = 0;
    
    shashtbl_insert(bank, 100, 200);
    
    UINT32 result = shashtbl_get(bank, 999);
    ASSERT_EQUAL(INVALID, result);
} END_TEST()

TEST(remove_element) {
    shashtbl_init();
    UINT32 bank = 0;
    UINT32 key = 100;
    UINT32 data = 200;
    
    shashtbl_insert(bank, key, data);
    ASSERT_EQUAL(data, shashtbl_get(bank, key));
    
    shashtbl_remove(bank, key);
    ASSERT_EQUAL(INVALID, shashtbl_get(bank, key));
} END_TEST()

TEST(remove_and_reinsert) {
    shashtbl_init();
    UINT32 bank = 0;
    
    shashtbl_insert(bank, 100, 200);
    shashtbl_remove(bank, 100);
    shashtbl_insert(bank, 100, 300);
    
    UINT32 result = shashtbl_get(bank, 100);
    ASSERT_EQUAL(300, result);
} END_TEST()

TEST(update_element) {
    shashtbl_init();
    UINT32 bank = 0;
    UINT32 key = 100;
    
    shashtbl_insert(bank, key, 200);
    ASSERT_EQUAL(200, shashtbl_get(bank, key));
    
    shashtbl_update(bank, key, 500);
    ASSERT_EQUAL(500, shashtbl_get(bank, key));
} END_TEST()

TEST(hash_collision_handling) {
    shashtbl_init();
    UINT32 bank = 0;
    
    UINT32 key1 = 1000;
    UINT32 key2 = 2000;
    UINT32 hash1 = hashfunc_RJ(key1) % HASH_BUCKET_SIZE;
    UINT32 hash2 = hashfunc_RJ(key2) % HASH_BUCKET_SIZE;
    
    while (hash1 != hash2 && key2 < 100000) {
        key2++;
        hash2 = hashfunc_RJ(key2) % HASH_BUCKET_SIZE;
    }
    
    if (hash1 == hash2) {
        shashtbl_insert(bank, key1, 100);
        shashtbl_insert(bank, key2, 200);
        
        ASSERT_EQUAL(100, shashtbl_get(bank, key1));
        ASSERT_EQUAL(200, shashtbl_get(bank, key2));
    }
} END_TEST()

TEST(free_node_pool_reuse) {
    shashtbl_init();
    UINT32 bank = 0;
    
    shashtbl_insert(bank, 100, 200);
    shashtbl_insert(bank, 101, 201);
    UINT32 initial_count = g_shashtbl[bank].num_elmts;
    
    shashtbl_remove(bank, 100);
    ASSERT_NOT_NULL(g_shashtbl[bank].free_node_pool);
    
    shashtbl_insert(bank, 102, 202);
    ASSERT_EQUAL(initial_count, g_shashtbl[bank].num_elmts);
} END_TEST()

TEST(stress_test_many_insertions) {
    shashtbl_init();
    UINT32 bank = 0;
    UINT32 num_items = 100;
    
    for (UINT32 i = 0; i < num_items; i++) {
        shashtbl_insert(bank, i, i * 10);
    }
    
    for (UINT32 i = 0; i < num_items; i++) {
        UINT32 result = shashtbl_get(bank, i);
        ASSERT_EQUAL(i * 10, result);
    }
} END_TEST()

END_TEST_SUITE()
