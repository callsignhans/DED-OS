//
// Created by rostyan on 03.12.2024.
//

#include "kernel_page_translator.h"
#include "_macroses.h"
#include "utility_4kb_allocator.h"
#include "utility_asm_fuctions.h"

void init_virtual_address() {
    pagging_create_allocator_PDE(12);
    pagging_create_allocator_metadata(12);
    create_virtual_kernel_with_pse();
}

void create_virtual_kernel_with_pse() {
    universal_4kb_table *page_dir = pagging_alloc_directory_table();
    pde first = pagging_alloc_PDE(TRUE, TRUE, FALSE);
    pde second = pagging_alloc_PDE(TRUE, TRUE, FALSE);
    pagging_set_pde_in_directory_table(page_dir, first, 0);
    pagging_set_pde_in_directory_table(page_dir, second, 1);
    set_CR3_api((u32)page_dir);
    expose_bit_CR4_api(4);
    expose_bit_CR0_api(31);
}
