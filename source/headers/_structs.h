//
// Created by adminguns on 25.11.2026.
//

#ifndef MBRBOOTLOADER__STRUCTS_H
#define MBRBOOTLOADER__STRUCTS_H

#include <stdarg.h>

#include "_macroses.h"

typedef struct utility_assert {
    int line;
    const char *name_function;
    const char *name_file;
    const char *condition;
    const char *massage;
    va_list arguments;
} kernel_assert;

#pragma pack(push, 1)
typedef struct context {
    u32 cr3;
    u32 edi;
    u32 esi;
    u32 ebp;
    u32 esp;
    u32 ebx;
    u32 edx;
    u32 ecx;
    u32 eax;
    u16 ss;
    u16 padding_0;
    u16 gs;
    u16 padding_1;
    u16 fs;
    u16 padding_2;
    u16 es;
    u16 padding_3;
    u16 ds;
    u16 padding_4;
    u32 vector;
    u32 error_code;
    u32 eip;
    u16 cs;
    u16 padding_5;
    u32 eflags;
    // Эти поля есть только в прирывании из user space
    u32 esp_user;
    u16 ss_user;
    u16 padding2_user;
} context;
#pragma pack(pop)

#pragma(push, 1)
typedef struct small_context {
    u32 cr3;
    u32 eip;
    u16 cs;
    u16 padding1;
    u32 eflags;
    // Эти поля есть только в прирывании из user space
    u32 esp;
    u16 ss;
    u16 padding2;
} small_context;
#pragma(pop)

#pragma pack(push, 1)
typedef struct task_state_segment {
    u16 prevous_task_link;
    u16 reserved;
    u32 esp0;
    u16 ss0;
    u16 reserved1;
    u32 esp1;
    u16 ss1;
    u16 reserved2;
    u32 esp2;
    u16 ss2;
    u16 reserved3;
    u32 cr3;
    u32 eip;
    u32 eflags;
    u32 eax;
    u32 ecx;
    u32 edx;
    u32 ebx;
    u32 esp;
    u32 ebp;
    u32 esi;
    u32 edi;
    u16 es;
    u16 reserved4;
    u16 cs;
    u16 reserved5;
    u16 ss;
    u16 reserved6;
    u16 ds;
    u16 reserved7;
    u16 fs;
    u16 reserved8;
    u16 gs;
    u16 reserved9;
    u16 LDT_segment_selector;
    u16 reserved10;
    u16 trap : 1;
    u16 reserved11 : 15;
    u16 iomap_base;
} task_state_segment;
#pragma pack(pop)

#endif // MBRBOOTLOADER__STRUCTS_H
