#include "utility_4kb_allocator.h"
#include "_macroses.h"
#include "kernel_panic.h"
#include "utility_assert.h"
#include "utility_endless_allocator.h"

static pagging_allocator g_page_allocator;

void pagging_create_allocator(pagging_allocator *allocator, size_t count_page) {
    allocator->next_alloc_address = NULL;
    allocator->ptr_free_page = NULL;
    allocator->start_address = endless_calloc(count_page, sizeof(void *), 4);
    allocator->limit_address = allocator->start_address =
        allocator->start_address + (count_page * sizeof(void *));
};
void *paging_malloc() {
    ASSERT(g_page_allocator.start_address == NULL,
           "global_pagging_allocator is not initialized");
    void *answer = NULL;
    if (g_page_allocator.limit_address <= g_page_allocator.next_alloc_address) {
        answer = g_page_allocator.next_alloc_address;
        g_page_allocator.next_alloc_address =
            g_page_allocator.next_alloc_address + sizeof(void *);
    } else if (g_page_allocator.ptr_free_page != NULL) {
        g_page_allocator.ptr_free_page = *g_page_allocator.ptr_free_page;
        answer = g_page_allocator.ptr_free_page;
    }
    if (answer == NULL) {
        kernel_panic("full memory used, cannot malloc page memory");
    }
    return (void *)(((u32)answer - (u32)g_page_allocator.start_address) *
                    (1024));
}
void paging_free(void *page_addres) {}
