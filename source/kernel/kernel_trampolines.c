#include "kernel_trampolines.h"

#include "utility_asm_fuctions.h"
#include "utility_endless_allocator.h"
#include <stddef.h>

static gate_descriptor *generate_idt(gate_type *type_interrupt_gates) {
    gate_descriptor *ans = endless_malloc(COUNT_INTERRUPT * sizeof(gate_descriptor), 32);
    for (size_t i = 0; i < COUNT_INTERRUPT; ++i) {
        trampoline_fn_t tramplin_ptr = NULL;
        if (i == 0x08 || (i >= 0x0A && i <= 0xE) || i == 0x11 || i == 0x15 || i == 0x1D ||
            i == 0x1E) {
            tramplin_ptr = kernel_create_trampoline(i, FALSE);
        } else {
            tramplin_ptr = kernel_create_trampoline(i, TRUE);
        }
        if (i != 0x76) {
            ans[i] = generate_gate_descriptor(tramplin_ptr, type_interrupt_gates[i], kernel);
        } else {
            ans[i] = generate_gate_descriptor(tramplin_ptr, type_interrupt_gates[i], application);
        }
    }
    return ans;
}

static gate_descriptor generate_gate_descriptor(void *trampoline_ptr, gate_type type,
                                                descriptor_privilege_level level) {
    gate_descriptor gate;
    gate.shift_low = (u16)((u32)trampoline_ptr);
    gate.selector_segment = get_cs_api();
    gate.reserve1 = 0;
    gate.gate_type = type;
    gate.reserve2 = 0;
    gate.dpl = level;
    gate.reserve3 = 1;
    gate.shift_height = (u16)((u32)trampoline_ptr >> 16);
    return gate;
}

void create_lidt(gate_type *type_interrupt_gates) {
    gate_descriptor *descriptor = generate_idt(type_interrupt_gates);
    table_gate_descriptor table;
    table.size = COUNT_INTERRUPT * sizeof(gate_descriptor) - 1;
    table.address = (u32)descriptor;
    lidt_api(&table);
}

trampoline_fn_t kernel_create_trampoline(const byte number_trampoline,
                                         const boolean with_dead_code) {
    const byte push_deadcode_command[10] = {0x68, 0xDE, 0xC0, 0xAD, 0xDE, 0x68, number_trampoline,
                                            0x00, 0x00, 0x00};
    const byte push_vector_command[5] = {0x68, number_trampoline, 0x00, 0x00, 0x00};
    const byte *run_time_add_command = NULL;
    size_t now_size = 0;
    if (with_dead_code) {
        now_size = SIZE_TRAMPOLINE_BASE + 10;
        run_time_add_command = push_deadcode_command;
    } else {
        now_size = SIZE_TRAMPOLINE_BASE + 5;
        run_time_add_command = push_vector_command;
    }
    byte *new_trampoline = endless_calloc(now_size, 1, 8);
    for (int i = 0; i < now_size; i++) {
        if (i < now_size - SIZE_TRAMPOLINE_BASE) {
            new_trampoline[i] = run_time_add_command[i];
        } else {
            new_trampoline[i] =
                ((byte *)trampoline_without_errorcode_start)[i - (now_size - SIZE_TRAMPOLINE_BASE)];
        }
    }
    return (void *)new_trampoline;
}
