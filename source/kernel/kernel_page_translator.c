//
// Created by rostyan on 03.12.2024.
//

#include "kernel_page_translator.h"
#include "_macroses.h"
#include "utility_4kb_allocator.h"
#include "utility_asm_fuctions.h"

void init_virtual_address() {
    pagging_create_allocator_PTE(1024 * 3);
    for (size_t i = 7; i < 80; i++) {
        pagging_kernel_pte_set_user_mode(i, TRUE);
    }
    create_virtual_kernel_with_pse();
}

void create_virtual_kernel_with_pse() {
    universal_4kb_table *page_dir = pagging_alloc_directory_table();
    set_CR3_api((u32)page_dir);
    expose_bit_CR4_api(4);
    expose_bit_CR0_api(31);
}
