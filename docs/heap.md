# Kernel Heap

The kernel heap provides dynamic memory allocation within kernel space.

## Configuration

- Heap virtual start address: `0xFFFFFFC800000000`
- Heap virtual end address: `0xFFFFFFD000000000` (exclusive)
- Heap virtual address space size: 32 GiB
- Page size: 4 KiB
- Allocation alignment: `alignof(max_align_t)` (16 bytes)

## Heap Layout

```text
KERNEL_HEAP_VIRT_START     heap_end       KERNEL_HEAP_VIRT_END
          |                    |                    |
          v                    v                    v
          +--------------------+--------------------+
          |     Heap range     |    Unused space    |
          +--------------------+--------------------+
```

The heap region extends from `KERNEL_HEAP_VIRT_START` to `KERNEL_HEAP_VIRT_END`.

`heap_end` marks the exclusive end of the current heap range. It is initially set to `KERNEL_HEAP_VIRT_START` and changes as the heap grows and shrinks.

## Heap Block

Each heap block consists of metadata followed by a payload.

The block metadata is represented by the following structure:

```c
struct heap_block {
  size_t size;
  struct heap_block *next;
};
```

- `size` - size of the payload in bytes
- `next` - pointer to the next free block, used only when the block is free

```text
+----------------+------------------------+
|    Metadata    |        Payload         |
+----------------+------------------------+
|    16 bytes    |       size bytes       |
```

## Free List

Free blocks are maintained in a singly linked list, sorted by ascending virtual address. Each free block's `next` field points to the next free block.

```text
        Free block      Free block              Free block
        +-----------+   +-----------+           +-----------+
        | size      |   | size      |           | size      |
head -->| next -----+-->| next -----+--> ... -->| next -----+--> NULL
        +-----------+   +-----------+           +-----------+
        |           |   |           |           |           |
        |  Payload  |   |  Payload  |           |  Payload  |
        |           |   |           |           |           |
        +-----------+   +-----------+           +-----------+
```

Keeping the list in address order makes it easier to identify and merge adjacent free blocks when inserting a free block.

## Heap Gap

A heap gap is an unmapped virtual address range within the heap range.

When a free block contains entire pages, those pages can be reclaimed by removing their heap mappings and returning the physical pages to the physical page allocator. This creates a gap unless the reclaimed range reaches `heap_end`, in which case the heap shrinks instead. Pages are reclaimed only if any remaining block fragments meet the minimum block size requirement.

Since gaps are unmapped, their metadata must be stored separately.

Each gap is represented by a gap descriptor:

```c
struct heap_gap {
  uintptr_t start;
  uintptr_t end;
  struct heap_gap *next;
};
```

- `start` - start address of the gap
- `end` - end address of the gap (exclusive)
- `next` - pointer to the next gap descriptor

Both `start` and `end` are page-aligned.

Before reclamation:

```text
     Page 1         Page 2         Page 3         Page 4
+-----+--------+--------------+--------------+--------+-----+
|     |        |              |              |        |     |
+-----+--------+--------------+--------------+--------+-----+
      |                                               |
      +----------------- Free block ------------------+
               |                             |
               +----- Reclaimable range -----+
```

After reclamation:

```text
             start                          end
               |                             |
               v                             v
+-----+--------+-----------------------------+--------+-----+
|     |  Free  |             Gap             |  Free  |     |
+-----+--------+-----------------------------+--------+-----+
```

## Gap List

Active gap descriptors are maintained in a singly linked list, sorted by ascending start address. Each gap descriptor's `next` field points to the next active gap descriptor.

```text
        Gap descriptor  Gap descriptor          Gap descriptor
        +-----------+   +-----------+           +-----------+
        | start     |   | start     |           | start     |
        | end       |   | end       |           | end       |
head -->| next -----+-->| next -----+--> ... -->| next -----+--> NULL
        +-----------+   +-----------+           +-----------+
```

Keeping the list in address order makes it easier to identify and merge adjacent gaps when inserting a gap.

## Gap Page

A gap page is a physical page used to store gap descriptors.

Gap pages are allocated directly from the physical page allocator rather than from the kernel heap because the heap depends on gap descriptors to manage unmapped space.

Each gap page consists of a page header followed by 170 gap descriptor slots.

```text
+---------------------+
|     Page header     |   8 bytes
+---------------------+
|   Descriptor slot   |  24 bytes
+---------------------+
|   Descriptor slot   |  24 bytes
+---------------------+
|         ...         |
+---------------------+
|   Descriptor slot   |  24 bytes
+---------------------+
|       Unused        |   8 bytes
+---------------------+
```

The page header is represented by the following structure:

```c
struct heap_gap_page {
  size_t used;
};
```

- `used` - number of gap descriptor slots currently in use

When a gap page is allocated, its `used` field is initialized to zero, and all its gap descriptors are added to the free gap list.

The `used` field is incremented when a gap descriptor is allocated and decremented when a gap descriptor is freed.

When `used` drops to zero, all gap descriptors belonging to the page are removed from the free gap list, and the page is returned to the physical page allocator.

## Free Gap List

Unused gap descriptors are maintained in a singly linked list. Each gap descriptor's `next` field points to the next unused gap descriptor.

```text
        Gap descriptor  Gap descriptor          Gap descriptor
        +-----------+   +-----------+           +-----------+
        | start     |   | start     |           | start     |
        | end       |   | end       |           | end       |
head -->| next -----+-->| next -----+--> ... -->| next -----+--> NULL
        +-----------+   +-----------+           +-----------+
```

The `start` and `end` fields are not used while a gap descriptor is in the free gap list.

When a gap descriptor is allocated, it is removed from the head of the free gap list, and when it is freed, it is inserted at the head of the list.

If the free gap list is empty when a gap descriptor is needed, a new gap page is allocated.

## Example Heap Layout

```text
KERNEL_HEAP_VIRT_START                                                 heap_end      KERNEL_HEAP_VIRT_END
|                                                                          |                   |
v                                                                          v                   v
     Page 1         Page 2         Page 3         Page 4         Page 5             ...
|--------------|--------------|--------------|--------------|--------------|-------------------|
+--------+-----------+--------+--------------+--------+--------------------+-------------------+
| Alloc  |   Alloc   |  Free  |     Gap      |  Free  |       Alloc        |   Unused space    |
+--------+-----------+--------+--------------+--------+--------------------+-------------------+
|                                                                          |
+------------------------------- Heap range -------------------------------+
```

## Allocation

The requested allocation size is rounded up to a multiple of `HEAP_ALIGNMENT` to meet the allocation alignment requirement.

### Finding a Free Block

The heap traverses the free list and selects the first free block whose payload size is at least the aligned allocation size.

If the space remaining after accounting for the allocation meets the minimum block size requirement, the free block is split into an allocated block and a free block. The resulting free block replaces the original block in the free list. Otherwise, the entire block is allocated and removed from the free list.

A pointer to the payload of the allocated block is returned.

Before splitting:

```text
+----------+---------------------------------------------------------+
| Metadata |                         Payload                         |
+----------+---------------------------------------------------------+
|                                                                    |
+---------------------------- Free block ----------------------------+
```

After splitting:

```text
+----------+----------------------+----------+-----------------------+
| Metadata |       Payload        | Metadata |        Payload        |
+----------+----------------------+----------+-----------------------+
|                                 |                                  |
+-------- Allocated block --------+----------- Free block -----------+
```

### Reusing Unmapped Space

If no suitable free block is found, the heap traverses the free list and the gap list in ascending address order to find a contiguous range large enough to accommodate the allocation.

The range may consist of a single gap or a combination of adjacent free blocks and gaps.

If a suitable range is found, physical pages are allocated and mapped into the gaps as needed. If a gap is partially mapped, the gap descriptor's `start` field is updated accordingly. If a gap is fully mapped, the gap descriptor is removed from the gap list and freed.

Each newly mapped page is inserted into the free list as a free block and merged with adjacent free blocks.

Once the necessary pages have been mapped, the heap searches the free list again.

Before mapping:

```text
                          1 page                  1 page         1 page
                     |--------------|        |--------------|--------------|
----+-------+--------+--------------+--------+-----------------------------+-------+----
... | Alloc |  Free  |     Gap      |  Free  |             Gap             | Alloc | ...
----+-------+--------+--------------+--------+-----------------------------+-------+----
            |                                      |                       |
            +----------- Required range -----------+                       |
            |                                                              |
            +---------------------- Available range -----------------------+
```

After mapping and merging:

```text
----+-------+-----------------------------------------------+--------------+-------+----
... | Alloc |                     Free                      |     Gap      | Alloc | ...
----+-------+-----------------------------------------------+--------------+-------+----
```

### Growing the Heap

If no suitable contiguous range is found within the current heap range, the heap grows by one page.

A physical page is allocated and mapped at `heap_end`, and `heap_end` is advanced by `PAGE_SIZE`.

The newly mapped page is inserted into the free list as a free block and merged with any adjacent free block.

The heap then searches the free list again.

The heap cannot grow beyond `KERNEL_HEAP_VIRT_END`.

Before growing:

```text
                         heap_end
                             |
                             v
----+-------------+----------+---------------------------------------
... |    Alloc    |   Free   |            Unused space            ...
----+-------------+----------+---------------------------------------
                             |--------------|
                                  1 page
```

After growing:

```text
                                        heap_end
                                            |
                                            v
----+-------------+-------------------------+------------------------
... |    Alloc    |          Free           |    Unused space     ...
----+-------------+-------------------------+------------------------
```

## Deallocation

When a block is freed, its metadata is located using the pointer to its payload.

### Coalescing Free Blocks

The freed block is inserted into the free list in ascending address order and merged with any adjacent free blocks.

Before deallocation:

```text
----+----------+---------------------+------------+----
... |   Free   |        Alloc        |    Free    | ...
----+----------+---------------------+------------+----
```

After deallocation and merging:

```text
----+---------------------------------------------+----
... |                    Free                     | ...
----+---------------------------------------------+----
```

### Reclaiming Physical Pages

After coalescing, the heap identifies any entire pages contained within the resulting free block.

The reclaimable range is initially set to the range of those pages and is adjusted if necessary to ensure that any remaining leading or trailing block fragments meet the minimum block size requirement.

If no reclaimable pages remain, the free block is left unchanged.

If reclaimable pages remain and the reclaimable range does not end at `heap_end`, the range is added to the gap list by either allocating a gap descriptor or merging with adjacent gaps. If the range ends at `heap_end`, the heap shrinks instead.

The reclaimable range is removed from the free list, preserving any remaining block fragments. The pages within the range are then unmapped and returned to the physical page allocator.

Before reclamation:

```text
                1 page         1 page
           |--------------|--------------|
----+---------------------------------------------+----
... |                    Free                     | ...
----+---------------------------------------------+----
           |                             |
           +----- Reclaimable range -----+
```

After reclamation:

```text
----+------+-----------------------------+--------+----
... | Free |             Gap             |  Free  | ...
----+------+-----------------------------+--------+----
```

### Shrinking the Heap

When the reclaimable range ends at `heap_end`, `heap_end` is moved back to the start of the reclaimable range.

If a gap immediately precedes the reclaimable range, `heap_end` is moved back further to the start of the gap. The corresponding gap descriptor is removed from the gap list and freed.

Before shrinking:

```text
                                                         heap_end
                                                             |
                                                             v
----+-----------+--------------+-----------------------------+-------------------
... |   Alloc   |     Gap      |            Free             |  Unused space  ...
----+-----------+--------------+-----------------------------+-------------------
                               |--------------|--------------|
                                    1 page         1 page
                               |                             |
                               +----- Reclaimable range -----+
```

After shrinking:

```text
            heap_end
                |
                v
----+-----------+----------------------------------------------------------------
... |   Alloc   |                        Unused space                         ...
----+-----------+----------------------------------------------------------------
```

## Software Interface

```c
void *kmalloc(size_t size);
void *kcalloc(size_t count, size_t size);
void kfree(void *ptr);
```

- `kmalloc()` - allocates a block of memory of at least the requested size
- `kcalloc()` - allocates zero-initialized memory for an array of elements
- `kfree()` - frees an allocated block of memory
