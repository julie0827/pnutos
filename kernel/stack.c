#include "stack.h"
#include "bitmap.h"
#include "kassert.h"
#include "memory_layout.h"
#include "page.h"
#include "panic.h"
#include "units.h"
#include "vm.h"

#include <stddef.h>

#define KERNEL_STACK_SIZE (16 * KIB)
#define KERNEL_STACK_GUARD_SIZE PAGE_SIZE
#define KERNEL_STACK_SLOT_SIZE (KERNEL_STACK_SIZE + KERNEL_STACK_GUARD_SIZE)

#define KERNEL_STACK_SLOT_COUNT \
  ((KERNEL_STACK_VIRT_END - KERNEL_STACK_VIRT_START) / KERNEL_STACK_SLOT_SIZE)

static uint8_t stack_bitmap[BITMAP_SIZE(KERNEL_STACK_SLOT_COUNT)];

static size_t stack_find_free_slot() {
  for (size_t i = 0; i < KERNEL_STACK_SLOT_COUNT; i++) {
    if (!bitmap_test(stack_bitmap, i)) return i;
  }

  return KERNEL_STACK_SLOT_COUNT;
}

static void stack_release_pages(uintptr_t stack_base, size_t size) {
  for (size_t i = 0; i < size; i += PAGE_SIZE) {
    uintptr_t vaddr = stack_base + i;
    uintptr_t paddr;

    if (!vm_translate_kernel(vaddr, &paddr)) panic("Failed to translate stack page");
    if (!vm_unmap_kernel(vaddr)) panic("Failed to unmap stack page");

    page_free((void *)paddr_to_direct_vaddr(paddr));
  }
}

void *kstack_alloc() {
  size_t index = stack_find_free_slot();

  if (index == KERNEL_STACK_SLOT_COUNT) return NULL;

  uintptr_t slot_base = KERNEL_STACK_VIRT_START + index * KERNEL_STACK_SLOT_SIZE;
  uintptr_t stack_base = slot_base + KERNEL_STACK_GUARD_SIZE;

  for (size_t i = 0; i < KERNEL_STACK_SIZE; i += PAGE_SIZE) {
    void *page = page_alloc();

    if (!page) {
      stack_release_pages(stack_base, i);

      return NULL;
    }

    uintptr_t paddr = direct_vaddr_to_paddr((uintptr_t)page);
    uintptr_t vaddr = stack_base + i;

    if (!vm_map_kernel(vaddr, paddr)) {
      page_free(page);
      stack_release_pages(stack_base, i);

      return NULL;
    }
  }

  bitmap_set(stack_bitmap, index);

  return (void *)stack_base;
}

void kstack_free(void *stack) {
  if (!stack) return;

  uintptr_t stack_base = (uintptr_t)stack;

  KASSERT(stack_base >= KERNEL_STACK_VIRT_START + KERNEL_STACK_GUARD_SIZE);
  KASSERT(stack_base <= KERNEL_STACK_VIRT_END - KERNEL_STACK_SIZE);

  uintptr_t slot_base = stack_base - KERNEL_STACK_GUARD_SIZE;
  size_t offset = slot_base - KERNEL_STACK_VIRT_START;

  KASSERT(offset % KERNEL_STACK_SLOT_SIZE == 0);

  size_t index = offset / KERNEL_STACK_SLOT_SIZE;

  KASSERT(index < KERNEL_STACK_SLOT_COUNT);
  KASSERT(bitmap_test(stack_bitmap, index));

  stack_release_pages(stack_base, KERNEL_STACK_SIZE);
  bitmap_clear(stack_bitmap, index);
}

uintptr_t kstack_top(const void *stack) {
  return (uintptr_t)stack + KERNEL_STACK_SIZE;
}
