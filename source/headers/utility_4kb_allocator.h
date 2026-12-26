//
// Created by rostyan on 03.12.2024.
//

#ifndef DEDOS_PAGE_ALLOCATOR_H
#define DEDOS_PAGE_ALLOCATOR_H
#include <stddef.h>

typedef struct {
    void *next_alloc_address;
    void **ptr_free_page;
    void *start_address;
    void *limit_address;
} pagging_allocator;

void pagging_create_allocator(pagging_allocator *allocator, size_t count_page);
void *paging_malloc();
void paging_free(void *page_addres);

#endif // DEDOS_PAGE_ALLOCATOR_H
