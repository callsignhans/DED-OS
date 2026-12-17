//
// Created by adminguns on 06.12.2026.
//

#ifndef MBRBOOTLOADER_KERNEL_TSS_H
#define MBRBOOTLOADER_KERNEL_TSS_H

#include "_macroses.h"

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


#endif // MBRBOOTLOADER_KERNEL_TSS_H
