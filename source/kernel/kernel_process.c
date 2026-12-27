//
// Created by callsignhans on 27.12.2026.
//

#include "kernel_process.h"

#include "_macroses.h"
#include "_structs.h"
#include "utility_4kb_allocator.h"
#include "utility_asm_fuctions.h"

extern task_state_segment main_tss;
extern byte gdt_start;
extern byte gdt_code_user;
extern byte gdt_data_user;

extern void jump_to_userspace(struct small_context *);

u32 programs[1024];

small_context process_create(void (*program)()) {
    struct small_context user_ctx;
    user_ctx.eip = (u32)program;
    user_ctx.cs = (u16)(&gdt_code_user - &gdt_start) | 0x3;
    user_ctx.eflags =
        (get_eflags() & 0b11111111111111111111110111111111) | 0b00000000000000000000001000000000;
    user_ctx.esp = 0x800000 - 4;
    user_ctx.ss = (u16)(&gdt_data_user - &gdt_start) | 0x3;
    user_ctx.padding1 = 0;
    user_ctx.padding2 = 0;

    clear_bit_CR0_api(31);
    universal_4kb_table *page_dir = pagging_alloc_directory_table();
    pde now_pde = pagging_alloc_page_table(TRUE, TRUE, TRUE);
    for (int j = 0; j < 1024; j++) {
        pte now_pte = pagging_alloc_PTE(now_pde.connecting_page, now_pde.write_mode, TRUE);
        pagging_set_pte_in_page_table(now_pde, now_pte, j);
    }
    pagging_set_pde_in_directory_table(page_dir, now_pde, 1);
    page_dir->array_pde[0].user_page = TRUE;
    expose_bit_CR0_api(31);
    user_ctx.cr3 = (u32)page_dir;
    return user_ctx;
}
void process_switch_program_to_new_program(small_context context) {
    set_CR3_api((u32)context.cr3);
    jump_to_userspace(&context);
}
void process_delete(context *) {}
