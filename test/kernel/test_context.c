#include "kernel/context.h"
#include "kernel/kassert.h"
#include "kernel/stack.h"
#include "kernel/task.h"
#include "test.h"

#include <stddef.h>

#define SWITCH_ROUNDS 100

extern bool context_test_regs(struct context *original, struct context *other);
extern void context_test_clobber_regs();

static struct context original_context;

static struct task *ping_task;
static struct task *pong_task;

static char sequence[SWITCH_ROUNDS * 2];
static size_t index;

static void ping() {
  for (size_t i = 0; i < SWITCH_ROUNDS; i++) {
    KASSERT(index < sizeof(sequence));

    sequence[index++] = 'A';

    context_switch(&ping_task->context, &pong_task->context);
  }

  context_switch(&ping_task->context, &original_context);
}

static void pong() {
  for (size_t i = 0; i < SWITCH_ROUNDS; i++) {
    KASSERT(index < sizeof(sequence));

    sequence[index++] = 'B';

    context_switch(&pong_task->context, &ping_task->context);
  }
}

static void test_context_switch() {
  index = 0;

  ping_task = task_create("ping", ping);
  pong_task = task_create("pong", pong);

  KASSERT(ping_task);
  KASSERT(pong_task);

  context_switch(&original_context, &ping_task->context);

  KASSERT(index == sizeof(sequence));

  for (size_t i = 0; i < sizeof(sequence); i += 2) {
    KASSERT(sequence[i] == 'A');
    KASSERT(sequence[i + 1] == 'B');
  }

  task_destroy(ping_task);
  task_destroy(pong_task);
}

static void test_context_registers() {
  struct context original = {};
  struct context other = {};

  void *stack = kstack_alloc();

  KASSERT(stack);

  other.ra = (uintptr_t)context_test_clobber_regs;
  other.sp = kstack_top(stack);

  KASSERT(context_test_regs(&original, &other));

  kstack_free(stack);
}

void test_context() {
  test_context_switch();
  test_context_registers();
}
