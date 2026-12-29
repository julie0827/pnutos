#pragma once

#include <stdint.h>

void *kstack_alloc();
void kstack_free(void *stack);

uintptr_t kstack_top(const void *stack);
