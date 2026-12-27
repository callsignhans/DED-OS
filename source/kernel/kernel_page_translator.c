//
// Created by rostyan on 03.12.2024.
//

#include "kernel_page_translator.h"
#include "_macroses.h"
#include "utility_4kb_allocator.h"
#include "utility_asm_fuctions.h"

void init_virtual_address() {
    pagging_create_allocator_PTE(1024 * 2);
    pagging_create_allocator_metadata(3);
    create_virtual_kernel_with_pse();
}

void create_virtual_kernel_with_pse() {
    universal_4kb_table *page_dir = pagging_alloc_directory_table();
    for (int i = 0; i < 2; i++) {
        pde now_pde = pagging_alloc_page_table(TRUE, TRUE, TRUE);
        for (int j = 0; j < 1024; j++) {
            pte now_pte;
            if (i == 0 && j >= 80 && j < 100) {
                now_pte = pagging_alloc_PTE(now_pde.connecting_page, now_pde.write_mode, FALSE);
            } else {
                now_pte = pagging_alloc_PTE(now_pde.connecting_page, now_pde.write_mode, TRUE);
            }
            pagging_set_pte_in_page_table(now_pde, now_pte, j);
        }
        pagging_set_pde_in_directory_table(page_dir, now_pde, i);
    }
    set_CR3_api((u32)page_dir);
    expose_bit_CR4_api(4);
    expose_bit_CR0_api(31);
}
