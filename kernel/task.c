#include "task.h"
#include "heap.h"
#include "panic.h"
#include "stack.h"
#include "string.h"

#include <stddef.h>

extern void task_entry();

static uint32_t next_task_id = 1;

struct task *task_create(const char *name, void (*entry)()) {
  struct task *task = kcalloc(1, sizeof(struct task));

  if (!task) return NULL;

  task->kernel_stack = kstack_alloc();

  if (!task->kernel_stack) {
    kfree(task);

    return NULL;
  }

  task->id = next_task_id++;
  task->state = TASK_RUNNABLE;

  task->context.ra = (uintptr_t)task_entry;
  task->context.sp = kstack_top(task->kernel_stack);
  task->context.s1 = (uintptr_t)entry;

  strncpy(task->name, name, TASK_NAME_MAX - 1)[TASK_NAME_MAX - 1] = '\0';

  return task;
}

[[noreturn]] void task_exit() {
  panic("Task exit not implemented");
}

void task_destroy(struct task *task) {
  if (!task) return;

  kstack_free(task->kernel_stack);
  kfree(task);
}
