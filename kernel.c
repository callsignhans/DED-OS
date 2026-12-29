#include "_macroses.h"
#include "_structs.h"
#include "driver_intel8259A.h"
#include "driver_vga.h"
#include "kernel_process.h"
#include "kernel_trampolines.h"
#include "utility_4kb_allocator.h"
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

extern void print_syscall(u32 hex);
extern void exit_syscall(u32 hex);

extern void jump_to_userspace(struct small_context *);

#define EXPEREMENT(Number) experement_##Number(&user_ctx)

i32 global_int1 = 0;
i32 global_fake = 0;

// Experemnt 1
// Условия: PD[0] указывает на одну большую страницу [0x0, 0x400000), US бит выставлен.
// Ожидаемое поведение: всё работает также, как и без включения paging.
void timer_1(const context *ctx) { global_int1 = 0; }
void userspace_program_1() {
    while (global_fake != 10) {
        print_syscall(global_int1++);
    }
}
void experement_1() {
    small_context sctx =
        process_create(userspace_program_1, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    pde_large_page large_pde = table->array_large_page[0];
    large_pde.connecting_page = 1;     // Бит 0: Present (P)
    large_pde.write_mode = 1;          // Бит 1: Read/Write (R/W)
    large_pde.user_page = 1;           // Бит 2: User/Supervisor (U/S)
    large_pde.pwt = 0;                 // Бит 3: Page-level write-through
    large_pde.pcd = 0;                 // Бит 4: Page-level cache disable
    large_pde.accessed = 0;            // Бит 5: Accessed (A)
    large_pde.dirty = 0;               // Бит 6: Dirty (D)
    large_pde.page_size = 1;           // Бит 7: Page Size (PS = 1 для 4 МБ)
    large_pde.global = 0;              // Бит 8: Global (G)
    large_pde.avl_bits = 0b111;        // Биты 9–11: Доступны для ОС
    large_pde.pat = 0;                 // Бит 12: Page Attribute Table
    large_pde.reserved = 0;            // Биты 13–21: Должны быть 0
    large_pde.high_10_bit_address = 0; // Биты 22–31: Физический адрес (выровнен на 4 МБ)
    table->array_large_page[0] = large_pde;
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 2
// Условия: PD[0] указывает на одну большую страницу [0x0, 0x400000), US бит сброшен.
// Ожидаемое поведение: kernel_panic по исключению #PF (Page Fault, вектор - 14) при переходе в
// пользовательский процесс.
void experement_2() {
    small_context sctx =
        process_create(userspace_program_1, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    pde_large_page large_pde = table->array_large_page[0];
    large_pde.connecting_page = 1;     // Бит 0: Present (P)
    large_pde.write_mode = 1;          // Бит 1: Read/Write (R/W)
    large_pde.user_page = 0;           // Бит 2: User/Supervisor (U/S)
    large_pde.pwt = 0;                 // Бит 3: Page-level write-through
    large_pde.pcd = 0;                 // Бит 4: Page-level cache disable
    large_pde.accessed = 0;            // Бит 5: Accessed (A)
    large_pde.dirty = 0;               // Бит 6: Dirty (D)
    large_pde.page_size = 1;           // Бит 7: Page Size (PS = 1 для 4 МБ)
    large_pde.global = 0;              // Бит 8: Global (G)
    large_pde.avl_bits = 0b111;        // Биты 9–11: Доступны для ОС
    large_pde.pat = 0;                 // Бит 12: Page Attribute Table
    large_pde.reserved = 0;            // Биты 13–21: Должны быть 0
    large_pde.high_10_bit_address = 0; // Биты 22–31: Физический адрес (выровнен на 4 МБ)
    table->array_large_page[0] = large_pde;
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 3
// Условия: PD[0] указывает на таблицу страниц, PTE которой последовательно указывают на 4Кб
// страницы в диапазоне [0x0, 0x400000), US бит PD[0] и всех PTE выставлен.
// Ожидаемое поведение: всё работает также, как и без включения paging.
void experement_3() {
    small_context sctx =
        process_create(userspace_program_1, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    table->array_pde[0].user_page = TRUE;
    for (size_t i = 0; i < 1024; i++) {
        pte now_pte = pagging_reset_pte_in_page_table(table->array_pde[0], i);
        now_pte.user_page = TRUE;
        pagging_set_pte_in_page_table(table->array_pde[0], now_pte, i);
    }
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 4
// Условия: PD[0] указывает на таблицу страниц, PTE которой последовательно указывают на 4Кб
// страницы в диапазоне [0x0, 0x400000), US бит PD[0] сброшен, а всех PTE - выставлен.
// Ожидаемое поведение: kernel_panic по исключению #PF.
void experement_4() {
    small_context sctx =
        process_create(userspace_program_1, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    table->array_pde[0].user_page = FALSE;
    for (size_t i = 0; i < 1024; i++) {
        pte now_pte = pagging_reset_pte_in_page_table(table->array_pde[0], i);
        now_pte.user_page = TRUE;
        pagging_set_pte_in_page_table(table->array_pde[0], now_pte, i);
    }
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 5
// Условия: PD[0] указывает на таблицу страниц, PTE которой последовательно указывают на 4Кб
// страницы в диапазоне [0x0, 0x400000), US бит PD[0] выставлен, а всех PTE - сброшен.
// Ожидаемое поведение: kernel_panic по исключению #PF.
void experement_5() {
    small_context sctx =
        process_create(userspace_program_1, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    table->array_pde[0].user_page = TRUE;
    for (size_t i = 0; i < 1024; i++) {
        pte now_pte = pagging_reset_pte_in_page_table(table->array_pde[0], i);
        now_pte.user_page = FALSE;
        pagging_set_pte_in_page_table(table->array_pde[0], now_pte, i);
    }
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 6
// Условия: PD[0] указывает на таблицу страниц, PTE которой последовательно указывают на 4Кб
// страницы в диапазоне [0x0, 0x400000), US бит PD[0] выставлен, у PTE, указывающих на диапазон
// [0x80000, 0x100000]), сброшен, у остальных PTE - выставлен.
// Ожидаемое поведение: всё работает также, как и без включения paging.
void experement_6() {
    small_context sctx =
        process_create(userspace_program_1, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    table->array_pde[0].user_page = TRUE;
    for (size_t i = 0; i < 1024; i++) {
        pte now_pte = pagging_reset_pte_in_page_table(table->array_pde[0], i);
        if (i >= 0x80 && i < 0x100) {
            now_pte.user_page = FALSE;
        } else {
            now_pte.user_page = TRUE;
        }
        pagging_set_pte_in_page_table(table->array_pde[0], now_pte, i);
    }
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 7
// Условия: В пользовательском процессе вместо системного вызова сделать printf.
// Ожидаемое поведение: kernel_panic по исключению #PF.
void userspace_program_2() {
    while (global_fake != 10) {
        print_hex(global_int1++);
    }
}
void experement_7() {
    small_context sctx =
        process_create(userspace_program_2, (u32)endless_malloc(4096, 32) + 4096, 0);
    universal_4kb_table *table = (universal_4kb_table *)sctx.cr3;
    clear_bit_CR0_api(31);
    table->array_pde[0].user_page = TRUE;
    for (size_t i = 0; i < 1024; i++) {
        pte now_pte = pagging_reset_pte_in_page_table(table->array_pde[0], i);
        if (i >= 0x80 && i < 0x100) {
            now_pte.user_page = FALSE;
        } else {
            now_pte.user_page = TRUE;
        }
        pagging_set_pte_in_page_table(table->array_pde[0], now_pte, i);
    }
    expose_bit_CR0_api(31);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 8
// Условия: PD[0] указывает на таблицу страниц, PTE которой последовательно указывают на 4Кб
// страницы в диапазоне [0x0, 0x400000), US бит PD[0] выставлен, у PTE, указывающих на диапазоны
// [0x0, 0x7000]) и [0x80000, 0x400000]), сброшен, у остальных PTE - выставлен.
// PD[1] указывает на таблицу страниц, выделенную, где скажет аллокатор, PTE которой указывают на
// 4Кб страницы, какие скажет аллокатор, все US биты выставлены, при прыжке в пользовательский
// процесс стек устанавливается в 0x800000.
// Ожидаеммое поведение: всё работает также, как и без включения paging.
void experement_8() {
    small_context sctx = process_create(userspace_program_1, 0x800000, 0x400000);
    intel8259_enable_device(device8259_timer, timer_1);
    process_switch_program_to_new_program(sctx);
}

// Experemnt 9
// Условия: Отделите создание VA-пространства программы от создания VA-пространства ядра, делайте
// первое только перед прыжком в userspace, в отбработчике системного вызова exit удаляйте VA-
// пространство завершившегося процесса, печатайте возвращаемое значение, инкрементируйте глобал и
// перезапускайте процесс.
// Ожидаемое поведение: довольно медленная печать глобала с инкрементом.
extern u32 test_u32;
extern void userspace_program_test_new_process();
void experement_9() {
    small_context user_ctx =
        process_create(userspace_program_test_new_process, 0x800000 - 4, 0x400000);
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
    experement_9();
}
