# Context Switching

Context switching allows the kernel to suspend one task and resume another by saving and restoring their execution contexts.

## Context Structure

An execution context is represented by `struct context`, which stores the register values needed to resume a task.

```c
struct context {
  uint64_t ra;
  uint64_t sp;

  uint64_t s0;
  uint64_t s1;
  uint64_t s2;
  uint64_t s3;
  uint64_t s4;
  uint64_t s5;
  uint64_t s6;
  uint64_t s7;
  uint64_t s8;
  uint64_t s9;
  uint64_t s10;
  uint64_t s11;
};
```

- `ra` - return address
- `sp` - stack pointer
- `s0`–`s11` - callee-saved registers

## Context Switch

The context switch routine saves the current register values into the old context and restores them from the new context.

Restoring `sp` switches to the new task's kernel stack. The routine then executes `ret`, which transfers control to the address stored in the restored `ra`.

## Software Interface

### Types

- `struct context` - see [Context Structure](#context-structure)

### Functions

```c
void context_switch(struct context *old, const struct context *new);
```

- `context_switch()` - assembly routine that saves the old execution context and restores the new execution context
