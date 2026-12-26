#include "utility_4kb_allocator.h"
#include "_macroses.h"
#include "kernel_panic.h"
#include "utility_assert.h"
#include "utility_endless_allocator.h"
#include <stddef.h>

static pagging_allocator g_page_allocator;
static pagging_allocator g_metadata_allocator;

void pagging_create_global_allocator(size_t count_page) {
    pagging_create_allocator(&g_page_allocator, count_page);
}

void pagging_create_allocator(pagging_allocator *allocator, size_t count_page) {
    allocator->ptr_free_page = NULL;
    allocator->start_address = endless_calloc(count_page, sizeof(void *), 4);
    allocator->next_alloc_address = allocator->start_address;
    allocator->limit_address = allocator->start_address + (count_page * sizeof(void *));
};
void *paging_malloc(boolean connecting_page, boolean write_mode, boolean user_page) {
    ASSERT(g_page_allocator.start_address != NULL, "global_pagging_allocator is not initialized");
    void *answer = NULL;
    if (g_page_allocator.limit_address > g_page_allocator.next_alloc_address) {
        answer = g_page_allocator.next_alloc_address;
        g_page_allocator.next_alloc_address = g_page_allocator.next_alloc_address + sizeof(void *);
    } else if (g_page_allocator.ptr_free_page != NULL) {
        answer = g_page_allocator.ptr_free_page;
        g_page_allocator.ptr_free_page = *g_page_allocator.ptr_free_page;
    }
    if (answer == NULL) {
        kernel_panic("full memory used, cannot malloc page memory");
    }

    u32 answer_u32 = (((u32)answer - (u32)g_page_allocator.start_address) * (1024));
    answer_u32 = connecting_page ? answer_u32 | 1 : answer_u32 & (-1 ^ 1);
    answer_u32 = write_mode ? answer_u32 | 0b10 : answer_u32 & (-1 ^ 0b10);
    answer_u32 = user_page ? answer_u32 | 0b100 : answer_u32 & (-1 ^ 0b100);
    return (void *)answer_u32;
}
void paging_free(void *page_addres) {
    u32 *real_page_address =
        (u32 *)(((u32)(page_addres) & (-1 ^ 0xFFF)) / 1024 + (u32)(g_page_allocator.start_address));
    *real_page_address = (u32)g_page_allocator.ptr_free_page;
    g_page_allocator.ptr_free_page = (void *)real_page_address;
}
