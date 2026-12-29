# Memory

The RAM base address and size are discovered from the DTB during boot. The linker script defines the boundaries of the machine-mode region, kernel image, kernel stack guard page, and kernel stack, and exposes them as linker symbols. The physical page allocator determines its bitmap and page pool boundaries during initialization. The kernel heap and stack regions are each assigned a dedicated virtual address range.

## Memory Regions

### Physical Memory

- RAM
- Machine-mode region
  - `.machine.text` section
  - `.machine.stack` section
- Kernel image
  - `.text` section
  - `.rodata` section
  - `.data` section
  - `.bss` section
- Kernel stack guard page
- Kernel stack
- Physical page allocator
  - Bitmap
  - Page pool

### Virtual Memory

- Kernel space
  - Kernel image
    - `.text` section
    - `.rodata` section
    - `.data` section
    - `.bss` section
  - Kernel stack
  - Physical page allocator
    - Bitmap
    - Page pool
  - Kernel heap region
  - Kernel stack region

## Software Interface

### `memory.h`

```c
void memory_init(uint64_t base, uint64_t size);

uint64_t memory_get_base();
uint64_t memory_get_end();
```

- `memory_init()` - initializes the RAM information
- `memory_get_base()` - returns the base address of RAM
- `memory_get_end()` - returns the exclusive end address of RAM

### `memory_info.h`

```c
void memory_print_info();
```

- `memory_print_info()` - prints physical and virtual memory region ranges and sizes

## Output

Example:

```text
===========================[ Physical Memory ]============================
ram:                 0x0000000080000000 - 0x0000000088000000 (   128 MiB)
machine:             0x0000000080000000 - 0x0000000080002000 (     8 KiB)
  .machine.text:     0x0000000080000000 - 0x0000000080001000 (     4 KiB)
  .machine.stack:    0x0000000080001000 - 0x0000000080002000 (     4 KiB)
kernel:              0x0000000080002000 - 0x000000008000d000 (    44 KiB)
  .text:             0x0000000080002000 - 0x0000000080009000 (    28 KiB)
  .rodata:           0x0000000080009000 - 0x000000008000a000 (     4 KiB)
  .data:             0x000000008000a000 - 0x000000008000b000 (     4 KiB)
  .bss:              0x000000008000b000 - 0x000000008000d000 (     8 KiB)
kernel stack guard:  0x000000008000d000 - 0x000000008000e000 (     4 KiB)
kernel stack:        0x000000008000e000 - 0x0000000080012000 (    16 KiB)
page allocator:      0x0000000080012000 - 0x0000000088000000 (131000 KiB)
  bitmap:            0x0000000080012000 - 0x0000000080013000 (     4 KiB)
  page pool:         0x0000000080013000 - 0x0000000088000000 (130996 KiB)
============================[ Virtual Memory ]============================
kernel:              0xffffffc000002000 - 0xffffffc00000d000 (    44 KiB)
  .text:             0xffffffc000002000 - 0xffffffc000009000 (    28 KiB)
  .rodata:           0xffffffc000009000 - 0xffffffc00000a000 (     4 KiB)
  .data:             0xffffffc00000a000 - 0xffffffc00000b000 (     4 KiB)
  .bss:              0xffffffc00000b000 - 0xffffffc00000d000 (     8 KiB)
kernel stack:        0xffffffc00000e000 - 0xffffffc000012000 (    16 KiB)
page allocator:      0xffffffc000012000 - 0xffffffc008000000 (131000 KiB)
  bitmap:            0xffffffc000012000 - 0xffffffc000013000 (     4 KiB)
  page pool:         0xffffffc000013000 - 0xffffffc008000000 (130996 KiB)
kernel heap region:  0xffffffc800000000 - 0xffffffd000000000 (    32 GiB)
kernel stack region: 0xffffffd000000000 - 0xffffffd040000000 (     1 GiB)
```
