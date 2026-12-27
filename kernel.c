#include "_macroses.h"
#include "_structs.h"
#include "driver_intel8259A.h"
#include "driver_vga.h"
#include "kernel_page_translator.h"
#include "kernel_process.h"
#include "kernel_trampolines.h"
#include "utility_asm_fuctions.h"
#include "utility_assert.h"
#include "utility_endless_allocator.h"
#include "utility_printf.h"

extern task_state_segment main_tss;
extern byte gdt_start;
extern byte gdt_code;
extern byte gdt_data;
extern byte gdt_code_user;
extern byte gdt_data_user;

extern void print_syscall(int hex);

extern void jump_to_userspace(struct small_context *);

#define EXPEREMENT(Number) experement_##Number(&user_ctx)

i32 global_int1 = 0;
i32 global_fake = 0;

// Experemnt 1
void experement_1() {
    small_context user_ctx = process_create(endless_loop);
    process_switch_program_to_new_program(user_ctx);
}

// Experemnt 2
void userspace_program_2() {
    print_fyr("Hello from userspace program 2!");
    endless_loop();
}
void experement_2() {
    small_context user_ctx = process_create(userspace_program_2);
    process_switch_program_to_new_program(user_ctx);
}

// Experemnt 3
void userspace_program_3() {
    while (global_fake != 10) {
        global_int1++;
        print_fyr("%d ", global_int1);
    }
}
void experement_3(struct small_context *user_ctx) { user_ctx->eip = (u32)userspace_program_3; }

// Experemnt 4
extern int get_esp();
void userspace_program_4() {
    print_fyr("Now esp: %x", get_esp());
    endless_loop();
}
void experement_4(struct small_context *user_ctx) { user_ctx->eip = (u32)userspace_program_4; }

// Experemnt 5
void userspace_program_5() {
    cli_api();
    endless_loop();
}
void experement_5(struct small_context *user_ctx) { user_ctx->eip = (u32)userspace_program_5; }

// Experemnt 6
void timer_6(const context *ctx) {
    print_fyr("Now esp: %x", get_esp());
    endless_loop();
}
void userspace_program_6() {
    while (global_fake != 10) {
        global_int1++;
        print_fyr("%d ", global_int1);
    }
}
void experement_6(struct small_context *user_ctx) {
    user_ctx->eip = (u32)userspace_program_6;
    intel8259_enable_device(device8259_timer, timer_6);
}

// Experemnt 7
void timer_7(const context *ctx) { global_int1 = 0; }
void userspace_program_7() {
    while (global_fake != 10) {
        global_int1++;
        print_fyr("%d ", global_int1);
    }
}
void experement_7(struct small_context *user_ctx) {
    user_ctx->eip = (u32)userspace_program_7;
    intel8259_enable_device(device8259_timer, timer_7);
}

// Experemnt 8
void timer_8(const context *ctx) { global_int1 = 0; }
void userspace_program_8() {
    while (global_fake != 10) {
        global_int1++;
        if (global_int1 != 0) {
            print_fyr("%d ", global_int1);
        } else {
            print_fyr("GOTCHA!");
            endless_loop();
        }
    }
}
void experement_8(struct small_context *user_ctx) {
    user_ctx->eip = (u32)userspace_program_8;
    intel8259_enable_device(device8259_timer, timer_8);
}

// Experemnt 9
void timer_9(const context *ctx) {}
void userspace_program_9() { (&gdt_code)[5] = (&gdt_code)[5] & 0x01111111; }
void experement_9(struct small_context *user_ctx) {
    user_ctx->eip = (u32)userspace_program_9;
    intel8259_enable_device(device8259_timer, timer_9);
}

// Experemnt 10
void timer_10(const context *ctx) { global_int1 = 0; }
void userspace_program_10() {
    while (global_fake != 10) {
        print_syscall(global_int1++);
    }
}
void experement_10() {
    small_context user_ctx = process_create(userspace_program_10);
    intel8259_enable_device(device8259_timer, timer_10);
    process_switch_program_to_new_program(user_ctx);
}

void kernel_entry() {
    ASSERT(sizeof(gate_descriptor) == 8, "size gate_descriptor must equal 8 bytes, now size is %d",
           sizeof(gate_descriptor))
    vga_init();
    endless_allocator_init();

    init_virtual_address();
    gate_type *gates = endless_calloc(256, sizeof(gate_type), 1);
    for (int i = 0; i < 256; ++i) {
        gates[i] = interrupt_gate;
    }
    create_lidt(gates);
    intel8258A_configure_all(TRUE, TRUE);
    /*
        small_context user_ctx = process_create();
        struct small_context user_ctx;
        user_ctx.eip = (u32)NULL;
        user_ctx.cs = (u16)(&gdt_code_user - &gdt_start) | 0x3;
        user_ctx.eflags =
            (get_eflags() & 0b11111111111111111111110111111111) |
       0b00000000000000000000001000000000; user_ctx.esp = 0x800000 - 4; user_ctx.ss =
       (u16)(&gdt_data_user - &gdt_start) | 0x3; user_ctx.padding1 = 0; user_ctx.padding2 = 0;

    EXPEREMENT(10);
    jump_to_userspace(&user_ctx);
    */
    experement_10();
}
