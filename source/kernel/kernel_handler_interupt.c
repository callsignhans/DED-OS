//
// Created by modnick on 23.11.2024.
//

#include "kernel_handler_interupt.h"

#include "_structs.h"
#include "driver_intel8259A.h"
#include "kernel_panic.h"
#include "utility_printf.h"

void interrupt_handler(context *ctx) {

    if ((ctx->vector >= START_VECTOR_MASTER &&
         ctx->vector < END_VECTOR_MASTER) ||
        (ctx->vector >= START_VECTOR_SLAVE && ctx->vector < END_VECTOR_SLAVE)) {
        intel8259_start_interrupt(ctx->vector, ctx);
        return;
    }
    switch (ctx->vector) {
    case 0x76: {
        print_hex(ctx->eax);
        print_fyr("\n\r");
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
