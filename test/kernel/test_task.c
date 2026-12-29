#include "kernel/kassert.h"
#include "kernel/page.h"
#include "kernel/stack.h"
#include "kernel/task.h"
#include "kernel/vm.h"
#include "string.h"
#include "test.h"

#include <stddef.h>
#include <stdint.h>

extern void task_entry();

static void dummy_entry() {}

static void test_task_create() {
  struct task *task1 = task_create("task1", dummy_entry);
  struct task *task2 = task_create("task2", dummy_entry);

  KASSERT(task1);
  KASSERT(task2);

  KASSERT(task1->id != task2->id);

  KASSERT(task1->state == TASK_RUNNABLE);
  KASSERT(task2->state == TASK_RUNNABLE);

  KASSERT(task1->kernel_stack);
  KASSERT(task2->kernel_stack);
  KASSERT(task1->kernel_stack != task2->kernel_stack);

  KASSERT(task1->context.ra == (uintptr_t)task_entry);
  KASSERT(task1->context.sp == kstack_top(task1->kernel_stack));
  KASSERT(!task1->context.s0);
  KASSERT(task1->context.s1 == (uintptr_t)dummy_entry);

  KASSERT(task2->context.ra == (uintptr_t)task_entry);
  KASSERT(task2->context.sp == kstack_top(task2->kernel_stack));
  KASSERT(!task2->context.s0);
  KASSERT(task2->context.s1 == (uintptr_t)dummy_entry);

  KASSERT(!strcmp(task1->name, "task1"));
  KASSERT(!strcmp(task2->name, "task2"));

  task_destroy(task1);
  task_destroy(task2);
}

static void test_task_name_truncation() {
  struct task *task =
      task_create("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ", dummy_entry);

  KASSERT(task);

  KASSERT(task->name[TASK_NAME_MAX - 1] == '\0');
  KASSERT(!strcmp(task->name, "abcdefghijklmnopqrstuvwxyzABCDE"));

  task_destroy(task);
}

static void test_task_destroy() {
  size_t initial_free_count = page_free_count();

  struct task *task = task_create("task", dummy_entry);

  KASSERT(task);

  uintptr_t base = (uintptr_t)task->kernel_stack;
  uintptr_t top = kstack_top(task->kernel_stack);

  task_destroy(task);

  uintptr_t paddr;

  for (uintptr_t va = base; va < top; va += PAGE_SIZE) {
    KASSERT(!vm_translate_kernel(va, &paddr));
  }

  KASSERT(page_free_count() == initial_free_count);
}

void test_task() {
  size_t initial_free_count = page_free_count();

  test_task_create();
  test_task_name_truncation();
  test_task_destroy();

  KASSERT(page_free_count() == initial_free_count);
}
