# Topic 06 — Physical Page Frames and Buddy Allocator

## Learning Goal

Understand physical page frames, `struct page`, buddy allocator orders,
split/coalesce behavior, zones, fragmentation, and physical-contiguous
allocation.

---

# 1. Physical Page Frame

A physical page frame is a page-sized block in physical RAM.

On a 4K system:

```text
page frame size = 4096 bytes
PFN = physical_address / 4096
physical_address = PFN * 4096 + offset
```

ARM64 page granule may be 4K, 16K, or 64K. The kernel's `PAGE_SIZE`
depends on the selected granule.

The CPU MMU translates virtual addresses to physical addresses. The physical
page frame is the RAM block selected by the PTE/PFN.

## `struct page`

`struct page` is Linux software metadata for a physical page frame.

It contains/uses fields for:

- Page flags
- Reference count
- Mapping
- LRU
- Compound page
- Zone/node
- Page ownership
- Recovery/accounting

The exact fields change by kernel release.

`struct page` is not the PTE and is not the physical RAM itself.

---

# 2. Buddy Allocator

The buddy allocator manages free physical page blocks.

It uses orders:

```text
order 0 -> 1 page
order 1 -> 2 pages
order 2 -> 4 pages
order 3 -> 8 pages
...
order n -> 2^n pages
```

For order `n`, the allocation is physically contiguous:

```text
2^n contiguous page frames
```

The buddy allocator maintains free lists by:

- Zone
- Migration type
- Order
- Node
- Per-CPU or other optimization

The exact free-list organization changes by kernel release.

---

# 3. Split

If an order-3 block is available but order-1 is requested:

```text
order 3: 8 pages
    -> split into two order-2 blocks
    -> split one order-2 into two order-1 blocks
    -> allocate one order-1 block
    -> keep other order-1 block free
```

The allocator splits larger blocks until the requested order is available.

The unused buddies remain in the free lists.

---

# 4. Coalesce

If adjacent free buddies are both free:

```text
two order-1 blocks
    -> coalesce into one order-2 block
```

Coalescing restores larger contiguous free blocks.

The buddy allocator can coalesce only:

- Adjacent physical blocks
- Same order
- Same zone/migration constraints
- Correct buddy relationship

---

# 5. Free Area

The free area contains lists of free blocks by order.

Example:

```text
free_area[0] -> order-0 free blocks
free_area[1] -> order-1 free blocks
free_area[2] -> order-2 free blocks
...
```

`/proc/buddyinfo` displays free blocks by zone and order.

Example:

```text
Node 0, zone DMA      0 0 0 0 0 0 0 0 0 0 0
Node 0, zone Normal   10 5 3 2 1 0 0 0 0 0 0
```

Each number is the count of free buddy blocks for that order.

The exact zone names and order counts vary.

---

# 6. Allocation Flow

Typical allocation path:

```text
alloc_pages
    -> __alloc_pages
    -> __alloc_pages_nodemask
    -> get_page_from_freelist
    -> zone selection
    -> rmqueue
    -> __rmqueue
    -> free_area[order]
    -> return page
```

The exact call chain changes by kernel release.

## Allocation Flags

GFP flags control:

- Sleep versus atomic
- Zone preference
- DMA requirements
- Reclaim behavior
- Highmem behavior
- Movability
- OOM behavior

Examples:

| Flag | Meaning |
|---|---|
| `GFP_KERNEL` | Sleepable kernel allocation |
| `GFP_ATOMIC` | No sleep |
| `GFP_DMA` | DMA zone |
| `GFP_DMA32` | 32-bit DMA address |
| `GFP_HIGHUSER` | User high memory |
| `__GFP_COMP` | Compound page |
| `__GFP_ZERO` | Zero page |

---

# 7. Fragmentation

External fragmentation:

- Free pages exist.
- No sufficiently large contiguous block exists.

Example:

```text
many free order-0 pages
but no order-3 contiguous block
```

Internal fragmentation:

- Allocation uses a larger block than requested.

Example:

- Order-2 allocation returns 4 pages.
- The caller uses only one page.

The buddy allocator trades:

- Contiguous allocation
- Free-block coalescing
- Internal fragmentation
- Allocation speed

---

# 8. High-Order Allocation

High-order allocation requests:

- 2^n contiguous pages
- A large physical range
- DMA-compatible memory
- Huge page backing

High-order allocation can fail because:

- Free block unavailable
- Fragmentation
- Zone restrictions
- DMA limits
- Memory pressure
- Migration restrictions

Compaction and reclaim can help.

---

# 9. ARM Hardware Insight

ARM hardware:

- CPU MMU translates virtual to physical.
- DMA engine uses bus/DMA address.
- SMMU/IOMMU can translate device IOVA.
- Cache coherency affects DMA.
- Some DMA devices require contiguous physical pages.
- ARM server memory topology may include NUMA.

Linux buddy allocator:

- Allocates physical page frames.
- Chooses zone/node.
- Applies GFP flags.
- May return contiguous pages.
- Does not know device DMA address width.

DMA APIs may:

- Allocate physically contiguous pages.
- Create SMMU/IOMMU mappings.
- Use scatter/gather.
- Use bounce buffers.

---

# 10. Linux Software Insight

Linux buddy allocator decides:

- Which free block is selected.
- Which zone/node is considered.
- Whether to split/coalesce.
- Whether to reclaim/compact.
- Whether to fail allocation.
- Which migration type is used.

ARM hardware:

- Uses the physical PFN from PTE.
- Performs cache/DMA behavior according to attributes.
- Does not select a free page.

---

# 11. Kernel Module Example

[`examples/06_buddy_demo.c`](../examples/06_buddy_demo.c) is a loadable
kernel module.

It:

- Accepts `order` module parameter.
- Accepts `count` module parameter.
- Calls `alloc_pages(GFP_KERNEL | __GFP_COMP, order)`.
- Calls `page_to_pfn`.
- Calls `pfn_to_page`.
- Prints PFN and page address.
- Holds allocated pages until unload.
- Calls `__free_pages` on unload.

Build with a complete kernel source tree:

```bash
cd examples
make modules
sudo insmod 06_buddy_demo.ko order=2 count=2
dmesg | tail
cat /proc/buddyinfo
sudo rmmod 06_buddy_demo
dmesg | tail
```

The current WSL headers lack a complete Kbuild Makefile, so the module cannot
be built in this environment.

The module is educational. It does not inspect internal free lists.

---

# 12. User-Space Observer

[`examples/06_buddy_observe.c`](../examples/06_buddy_observe.c) reads:

- `/proc/buddyinfo`
- `/proc/pagetypeinfo`

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    06_buddy_observe.c -o 06_buddy_observe
./06_buddy_observe
```

The observer cannot read buddy free lists directly. `/proc/buddyinfo` is a
diagnostic interface.

---

# 13. Common Misconceptions

## `alloc_pages` Is a Virtual Allocation

False. `alloc_pages` returns physical page frames.

## `struct page` Is the Physical RAM

False. It is Linux metadata.

## Order 2 Allocates 2 Pages

False. Order 2 allocates `2^2 = 4` pages.

## Buddy Allocator Guarantees Every Physical Page Is Contiguous

False. It guarantees contiguous pages for the requested order.

## `vmalloc` Uses Buddy Allocator Contiguity

False. `vmalloc` provides virtual continuity; physical pages may be scattered.

---

# 14. Review Questions

1. What is a PFN?
2. What is `struct page`?
3. What does order 3 mean?
4. What is buddy split?
5. What is buddy coalesce?
6. What is external fragmentation?
7. What is internal fragmentation?
8. What does `GFP_ATOMIC` mean?
9. Why may high-order allocation fail?
10. Why is `vmalloc` different from `alloc_pages`?

---

# 15. Next Topic

Topic 07 — Zones, NUMA, and Memory Topology.

After Topic 06:

- Physical page frames and PFN are clear.
- Buddy order/split/coalesce are clear.
- Physical contiguous allocation is clear.
- The next topic adds zone/node/NUMA placement policy.
