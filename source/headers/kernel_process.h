//
// Created by callsignhans on 27.12.2026.
//

#ifndef KERNEL_PROCESS_H
#define KERNEL_PROCESS_H

#include "_structs.h"

small_context process_create(void (*program)());

void process_switch_program_to_new_program(small_context context);
void process_switch_program(context context);
void process_delete(context *);

#endif // KERNEL_PROCESS_H
