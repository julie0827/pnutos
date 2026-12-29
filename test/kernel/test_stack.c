#include "kernel/kassert.h"
#include "kernel/page.h"
#include "kernel/stack.h"
#include "kernel/vm.h"
#include "string.h"
#include "test.h"

#include <stddef.h>
#include <stdint.h>

static void test_kstack_alloc() {
  void *stack1 = kstack_alloc();
  void *stack2 = kstack_alloc();

  KASSERT(stack1);
  KASSERT(stack2);

  uintptr_t base1 = (uintptr_t)stack1;
  uintptr_t base2 = (uintptr_t)stack2;
  uintptr_t top1 = kstack_top(stack1);
  uintptr_t top2 = kstack_top(stack2);

  KASSERT(top1 <= base2 || top2 <= base1);

  uintptr_t paddr;

  KASSERT(!vm_translate_kernel(base1 - PAGE_SIZE, &paddr));
  KASSERT(!vm_translate_kernel(base2 - PAGE_SIZE, &paddr));

  memset(stack1, 0xAB, top1 - base1);
  memset(stack2, 0xCD, top2 - base2);

  for (uintptr_t va = base1; va < top1; va++) {
    KASSERT(*(uint8_t *)va == 0xAB);
  }

  for (uintptr_t va = base2; va < top2; va++) {
    KASSERT(*(uint8_t *)va == 0xCD);
  }

  kstack_free(stack1);
  kstack_free(stack2);
}

static void test_kstack_top() {
  void *stack = kstack_alloc();

  KASSERT(stack);

  uintptr_t base = (uintptr_t)stack;
  uintptr_t top = kstack_top(stack);

  KASSERT(top > base);
  KASSERT(top % 16 == 0);

  kstack_free(stack);
}

static void test_kstack_free() {
  size_t initial_free_count = page_free_count();

  void *stack = kstack_alloc();

  KASSERT(stack);

  uintptr_t base = (uintptr_t)stack;
  uintptr_t top = kstack_top(stack);

  kstack_free(stack);

  uintptr_t paddr;

  for (uintptr_t va = base; va < top; va += PAGE_SIZE) {
    KASSERT(!vm_translate_kernel(va, &paddr));
  }

  stack = kstack_alloc();

  KASSERT(stack);
  KASSERT((uintptr_t)stack == base);

  kstack_free(stack);

  KASSERT(page_free_count() == initial_free_count);
}

void test_stack() {
  size_t initial_free_count = page_free_count();

  test_kstack_alloc();
  test_kstack_top();
  test_kstack_free();

  KASSERT(page_free_count() == initial_free_count);
}
