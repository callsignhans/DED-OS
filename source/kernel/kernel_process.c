//
// Created by callsignhans on 27.12.2026.
//

#include "kernel_process.h"

#include "_macroses.h"
#include "_structs.h"
#include "driver_intel8259A.h"
#include "kernel_panic.h"
#include "utility_4kb_allocator.h"
#include "utility_asm_fuctions.h"
#include <stddef.h>

extern task_state_segment main_tss;
extern byte gdt_start;
extern byte gdt_code;
extern byte gdt_data;
extern byte gdt_code_user;
extern byte gdt_data_user;

extern void jump_to_userspace(struct small_context *);

/// По нулевому адресу лежит вечный процесс ядра, нужен, чтоб хранить адресное пространство, когда
/// все программы завершили работу, попытка перейти в него приведёт к ошибке
context programs[128];

void init_virtual_address() {
    pagging_create_allocator_PTE(1024 * 10);
    for (size_t i = 0x7; i < 0x80; i++) {
        pagging_kernel_pte_set_user_mode(i, TRUE);
    }
    universal_4kb_table *page_dir = pagging_alloc_directory_table();
    context ctx = (context){0};
    ctx.cr3 = (u32)page_dir;
    programs[0] = ctx;
    set_CR3_api((u32)page_dir);
    expose_bit_CR4_api(4);
    expose_bit_CR0_api(31);
}

context create_full_context(small_context sctx) {
    context ctx;
    ctx.cr3 = sctx.cr3;
    ctx.edi = 0;
    ctx.esi = 0;
    ctx.ebp = 0;
    ctx.esp = 0;
    ctx.ebx = 0;
    ctx.edx = 0;
    ctx.ecx = 0;
    ctx.eax = 0;
    ctx.ss = gdt_data_user - gdt_start;
    ctx.padding_0 = 0;
    ctx.gs = (u16)(&gdt_data_user - &gdt_start) | 0x3;
    ctx.padding_1 = 0;
    ctx.fs = (u16)(&gdt_data_user - &gdt_start) | 0x3;
    ctx.padding_2 = 0;
    ctx.es = (u16)(&gdt_data_user - &gdt_start) | 0x3;
    ctx.padding_3 = 0;
    ctx.ds = (u16)(&gdt_data_user - &gdt_start) | 0x3;
    ctx.padding_4 = 0;
    ctx.vector = 0xADADADAD;
    ctx.error_code = 0xADADADAD;
    ctx.eip = sctx.eip;
    ctx.cs = sctx.cs;
    ctx.padding_5 = 0;
    ctx.eflags = sctx.eflags;
    // Эти поля есть только в прирывании из user space
    ctx.esp_user = sctx.esp;
    ctx.ss_user = sctx.ss;
    ctx.padding2_user = 0;
    return ctx;
}

small_context process_create(void (*program)(), u32 stack_virutual_address, u32 size_user_space) {
    struct small_context user_ctx;
    user_ctx.eip = (u32)program;
    user_ctx.cs = (u16)(&gdt_code_user - &gdt_start) | 0x3;
    user_ctx.eflags =
        (get_eflags() & 0b11111111111111111111110111111111) | 0b00000000000000000000001000000000;
    user_ctx.esp = stack_virutual_address - 4; // 0x800000 - 4;
    user_ctx.ss = (u16)(&gdt_data_user - &gdt_start) | 0x3;
    user_ctx.padding1 = 0;
    user_ctx.padding2 = 0;

    clear_bit_CR0_api(31);
    universal_4kb_table *page_dir = pagging_alloc_directory_table();
    for (size_t i = 0; i < ALIGN_UP(size_user_space, 0x400000) / 0x400000; i++) {
        pde now_pde = pagging_alloc_page_table(TRUE, TRUE, TRUE);
        for (int j = 0; j < 1024; j++) {
            pte now_pte = pagging_alloc_PTE(now_pde.connecting_page, now_pde.write_mode, TRUE);
            pagging_set_pte_in_page_table(now_pde, now_pte, j);
        }
        pagging_set_pde_in_directory_table(page_dir, now_pde, i +1);
    }
    page_dir->array_pde[0].user_page = TRUE;
    expose_bit_CR0_api(31);
    user_ctx.cr3 = (u32)page_dir;
    for (size_t i = 1; i < 128; i++) {
        if (programs[i].cr3 == 0) {
            context full_context = create_full_context(user_ctx);
            programs[i] = full_context;
            break;
        }
    }
    return user_ctx;
}
context *process_get(u32 cr3) {
    for (size_t i = 1; i < 128; i++) {
        if (programs[i].cr3 == cr3) {
            return &programs[i];
        }
    }
    kernel_panic("Process with cr3 %x not found", cr3);
    return NULL;
}

void process_switch_program_to_new_program(small_context context) {
    set_CR3_api((u32)context.cr3);
    jump_to_userspace(&context);
}

void process_delete(context *ctx) {
    clear_bit_CR0_api(31);
    set_CR3_api(programs[0].cr3);
    universal_4kb_table *table = (universal_4kb_table *)ctx->cr3;
    for (size_t i = COUNT_KERNEL_PDE; i < 1024; i++) {
        if (pagging_get_pde_in_directory_table(table, i).avl_bits == 0b111) {
            pde removing_pde = pagging_reset_pde_in_directory_table(table, i);
            for (size_t j = 0; j < 1024; j++) {
                if (pagging_get_pte_in_page_table(removing_pde, j).avl_bits == 0b111) {
                    pte removing_pte = pagging_reset_pte_in_page_table(removing_pde, j);
                    pagging_free_PTE(removing_pte);
                }
            }
            pagging_free_page_table(removing_pde);
        }
    }
    pagging_free_directory_table(table);
    for (int i = 0; i < 128; i++) {
        if (programs[i].cr3 == ctx->cr3) {
            programs[i] = (context){0};
            break;
        }
    }
    expose_bit_CR0_api(31);
}
