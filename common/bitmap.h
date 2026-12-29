#pragma once

#include <stddef.h>
#include <stdint.h>

#define BITMAP_SIZE(bit_count) (((bit_count) + 7) / 8)

void bitmap_set(uint8_t *bitmap, size_t index);
void bitmap_clear(uint8_t *bitmap, size_t index);
bool bitmap_test(const uint8_t *bitmap, size_t index);
