# Kernel Stacks

Each task is dynamically allocated a kernel stack from a dedicated virtual address region within kernel space. These stacks are separate from the kernel stack statically reserved at link time.

## Configuration

- Stack virtual start address: `0xFFFFFFD000000000`
- Stack virtual end address: `0xFFFFFFD040000000` (exclusive)
- Stack virtual address space size: 1 GiB
- Page size: 4 KiB
- Stack size: 16 KiB
- Guard page size: 4 KiB
- Stack slot size: 20 KiB
- Stack pointer alignment: 16 bytes

## Stack Region Layout

```text
  KERNEL_STACK_VIRT_END  +------------------------+
                         |      Unused Space      |
                         +------------------------+
                         |          ...           |
                         +------------------------+  --+
                         |                        |    |
                         |     Stack (16 KiB)     |    |
                         |                        |    +-- Slot 1
                         |                        |    |  (20 KiB)
                         +------------------------+    |
                         |   Guard Page (4 KiB)   |    |
                         +------------------------+  --+
                         |                        |    |
                         |     Stack (16 KiB)     |    |
                         |                        |    +-- Slot 0
                         |                        |    |  (20 KiB)
                         +------------------------+    |
                         |   Guard Page (4 KiB)   |    |
KERNEL_STACK_VIRT_START  +------------------------+  --+
```

The stack region extends from `KERNEL_STACK_VIRT_START` to `KERNEL_STACK_VIRT_END` and is divided into fixed-size stack slots.

## Stack Slot

Each stack slot consists of a 4 KiB guard page followed by a 16 KiB stack.

```text
   Stack top  +------------------------+  High virtual address
              |                        |  |
              |     Stack (16 KiB)     |  | Stack growth
              |                        |  |
              |                        |  v
Stack bottom  +------------------------+
              |   Guard Page (4 KiB)   |
   Slot base  +------------------------+  Low virtual address
```

When a stack slot is allocated, the stack is backed by four physical pages that are mapped into contiguous virtual addresses. The physical pages do not need to be contiguous.

The stack grows from top to bottom. The guard page is left unmapped so that an access to it triggers a page fault.

## Stack Bitmap

A bitmap tracks whether each stack slot is free or allocated. Each stack slot is represented by one bit in the bitmap, with the bit index matching the slot index.

- `0` - free
- `1` - allocated

### Bitmap Size

The stack bitmap is stored in a statically allocated byte array. Since the stack region and each stack slot have fixed sizes, the bitmap size can be determined at compile time.

```text
Slot count = 1 GiB / 20 KiB
           = 52,428 (rounded down)

Bitmap size = 52,428 / 8
            = 6,554 bytes (rounded up)
```

## Allocation

The stack allocator searches the bitmap for the first free stack slot. If no free slot is found, the allocation fails.

The slot base address is calculated from the slot index, and the stack bottom is calculated by adding the guard page size to the slot base address. Four physical pages are allocated from the physical page allocator and mapped into the stack's virtual address range.

If a physical page allocation or mapping fails, any pages already mapped into the stack's virtual address range are unmapped, and any physical pages allocated for the stack are returned to the physical page allocator.

Once all four pages have been successfully mapped, the corresponding bit in the bitmap is set, and a pointer to the stack bottom is returned.

## Deallocation

The slot base address is calculated by subtracting the guard page size from the stack bottom, and the slot index is calculated from the slot base address.

The four pages mapped into the stack's virtual address range are unmapped, and the corresponding physical pages are returned to the physical page allocator.

The corresponding bit in the bitmap is cleared, making the stack slot available for future allocations.

## Software Interface

```c
void *kstack_alloc();
void kstack_free(void *stack);

uintptr_t kstack_top(const void *stack);
```

- `kstack_alloc()` - allocates a kernel stack
- `kstack_free()` - frees a kernel stack
- `kstack_top()` - returns the top address of a kernel stack
