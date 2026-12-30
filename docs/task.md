# Kernel Tasks

A kernel task is an independent flow of execution that runs in kernel mode. Each task has its own execution context and kernel stack, and all tasks share the kernel address space.

## Task Structure

A kernel task is represented by `struct task`.

```c
struct task {
  uint32_t id;
  enum task_state state;
  struct context context;
  void *kernel_stack;
  char name[TASK_NAME_MAX];
};
```

- `id` - unique task identifier
- `state` - task state
- `context` - execution context
- `kernel_stack` - pointer to the bottom of the kernel stack
- `name` - task name

## Task States

The state of a task is represented by `enum task_state`.

```c
enum task_state {
  TASK_RUNNABLE,
  TASK_RUNNING,
  TASK_SLEEPING,
  TASK_ZOMBIE,
};
```

- `TASK_RUNNABLE` - ready to run, waiting to be scheduled
- `TASK_RUNNING` - currently running
- `TASK_SLEEPING` - waiting to be woken up
- `TASK_ZOMBIE` - terminated and awaiting cleanup

## Task Creation

The task structure is allocated from the kernel heap, and a kernel stack is allocated from the stack allocator. If either allocation fails, the task structure is freed if needed, and `NULL` is returned.

Each task is assigned a unique task ID, initialized to the `TASK_RUNNABLE` state, and given a name.

### Initial Context

The context is zero-initialized, with the following registers set:

- `ra` - address of `task_entry`
- `sp` - top of the task's kernel stack
- `s1` - address of the task's entry function

When the task is scheduled for the first time, restoring this context sets `sp` to the top of the task's kernel stack and transfers control to `task_entry`.

## Task Entry

In the task's context, `ra` is initially set to the address of `task_entry` rather than the address of the task's entry function.

If `ra` were set directly to the address of the entry function, the context switch routine would transfer control to the function without updating `ra`. The function would therefore return to its own starting address.

To avoid this, the address of the entry function is stored in `s1`, and `task_entry` serves as the starting point for a newly created task.

```asm
task_entry:
    jalr ra, s1, 0
    call task_exit
```

The first instruction calls the task's entry function using the address stored in `s1` and sets `ra` to the address of the next instruction. When the function returns, `task_exit()` is called to terminate the task.

## Task Destruction

Task destruction releases the task's kernel stack and frees the task structure.

## Software Interface

### Constants

```c
#define TASK_NAME_MAX 32
```

- `TASK_NAME_MAX` - maximum task name length, including the null terminator

### Types

- `enum task_state` - see [Task States](#task-states)
- `struct task` - see [Task Structure](#task-structure)

### Functions

```c
struct task *task_create(const char *name, void (*entry)());
[[noreturn]] void task_exit();
void task_destroy(struct task *task);
```

- `task_create()` - creates a task
- `task_exit()` - terminates the currently running task (not yet implemented)
- `task_destroy()` - frees a task and its kernel stack
