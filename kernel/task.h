#pragma once

#include "context.h"

#include <stdint.h>

#define TASK_NAME_MAX 32

enum task_state {
  TASK_RUNNABLE,
  TASK_RUNNING,
  TASK_SLEEPING,
  TASK_ZOMBIE,
};

struct task {
  uint32_t id;
  enum task_state state;
  struct context context;
  void *kernel_stack;
  char name[TASK_NAME_MAX];
};

struct task *task_create(const char *name, void (*entry)());
[[noreturn]] void task_exit();
void task_destroy(struct task *task);
