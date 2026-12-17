//
// Created by modnick on 23.11.2024.
//

#ifndef FYRFYROS_HANDLER_INTERUPT_H
#define FYRFYROS_HANDLER_INTERUPT_H

#include "_structs.h"

void timer(context *ctx);

void interrupt_handler(context *ctx);

void trap_handler(const context *ctx);

#endif // FYRFYROS_HANDLER_INTERUPT_H
