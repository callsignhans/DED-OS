//
// Created by adminguns on 25.10.2026.
//

#ifndef MBRBOOTLOADER_UTILITY_ASM_FUCTIONS_H
#define MBRBOOTLOADER_UTILITY_ASM_FUCTIONS_H

#include "kernel_trampolines.h"

extern void cli_api();
extern void sti_api();
extern void endless_loop();
extern u16 get_cs_api();
extern void lidt_api(table_gate_descriptor *table);
extern void call_int_104();
extern byte inb_api(u16 port);
extern void outb_api(u16 port, byte data);
extern u32 get_eflags();
extern u32 get_CR3_api(u32 value);
extern void set_CR3_api(u32 value);
extern void expose_bit_CR4_api(byte number_bit);
extern void clear_bit_CR4_api(byte number_bit);
extern void expose_bit_CR0_api(byte number_bit);
extern void clear_bit_CR0_api(byte number_bit);
extern u32 get_status_virtual_address_api();

#endif // MBRBOOTLOADER_UTILITY_ASM_FUCTIONS_H
