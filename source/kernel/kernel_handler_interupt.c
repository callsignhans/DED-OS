//
// Created by modnick on 23.11.2024.
//

#include "kernel_handler_interupt.h"

#include "_structs.h"
#include "driver_intel8259A.h"
#include "kernel_panic.h"
#include "kernel_process.h"
#include "utility_asm_fuctions.h"
#include "utility_printf.h"

extern void print_syscall(u32 hex);
void userspace_program_test_new_process() {
    print_syscall(0x32515BDB);
    endless_loop();
}
void interrupt_handler(context *ctx) {

    if ((ctx->vector >= START_VECTOR_MASTER && ctx->vector < END_VECTOR_MASTER) ||
        (ctx->vector >= START_VECTOR_SLAVE && ctx->vector < END_VECTOR_SLAVE)) {
        intel8259_start_interrupt(ctx->vector, ctx);
        return;
    }
    switch (ctx->vector) {
    case 0x76: {
        switch (ctx->ecx) {
        case 0x32515: {
            print_hex(ctx->eax);
            print_fyr("\n\r");
            break;
        }
        case 0x74268: {
            print_fyr("Process %x stopped with code %d", ctx->cr3, ctx->eax);
            small_context sctx_new = process_create(userspace_program_test_new_process);
            process_delete(ctx);
            context *new_context = process_get(sctx_new.cr3);
            new_context->esp = ctx->esp;
            *ctx = *new_context;
            break;
        }
        }
        break;
    }
    default:
        trap_handler(ctx);
        break;
    }
}

void timer(context *ctx) {
    static int test = 0;
    vga_clear_screen();
    print_hex(test);
    test++;
    intel8259_eoi(master);
}

void trap_handler(const context *ctx) { kernel_panic("%c", ctx); }
