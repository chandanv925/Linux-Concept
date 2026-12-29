# Topic 09 — Allocation API Selection

## Learning Goal

Choose the correct Linux kernel allocation API for:

- Physical continuity
- Virtual continuity
- Size
- Sleep/atomic context
- DMA suitability
- Alignment
- Failure behavior
- Large buffer allocation

---

# 1. Allocation Properties

Every allocation API has properties:

| Property | Meaning |
|---|---|
| Virtual continuity | One contiguous kernel virtual range |
| Physical continuity | One contiguous physical page range |
| Sleepable | Allocation may sleep/reclaim |
| Atomic | Allocation cannot sleep |
| DMA suitable | Device-safe address/mapping |
| Alignment | Required address alignment |
| Size | Allocation size |
| Failure | NULL/error return |

No single API has every desirable property.

---

# 2. `kmalloc` / `kfree`

`kmalloc`:

- Allocates small kernel buffers.
- Uses SLUB/size classes.
- Returns kernel virtual address.
- Usually physically contiguous.
- Suitable for common kernel objects.
- Can sleep with `GFP_KERNEL`.
- Can be atomic with `GFP_ATOMIC`.

`kfree`:

- Frees `kmalloc` memory.
- Must use the matching API.
- Does not accept `vmalloc` memory.

## When to Use

- Small fixed-size buffers
- Structures
- Temporary kernel data
- Common object allocation
- DMA buffer only with DMA API

Do not use `kmalloc` for:

- Very large buffers
- DMA without DMA mapping
- Arbitrary large virtual ranges

---

# 3. `vmalloc` / `vfree`

`vmalloc`:

- Creates a contiguous kernel virtual range.
- Physical pages may be scattered.
- Uses page allocator for physical pages.
- Creates kernel page-table mappings.
- Can allocate large buffers.
- May sleep.

`vfree` frees `vmalloc` memory.

## When to Use

- Large virtual buffer
- Virtual continuity is required
- Physical continuity is not required
- Kernel memory may be scattered

Do not use `vmalloc` for:

- DMA device buffer
- Atomic allocation
- Very frequent allocation/free
- Hardware requiring physical continuity

---

# 4. `alloc_pages` / `free_pages`

`alloc_pages`:

- Allocates physical page frames.
- Order `n` allocates `2^n` contiguous pages.
- Returns `struct page`.
- Uses buddy allocator.
- Can use GFP flags.
- Supports DMA zones.

`free_pages`/`__free_pages`:

- Frees the allocation.
- Requires matching order.

## When to Use

- Physical page frames
- Page-level allocation
- Huge-page backing
- DMA physical-contiguous buffer
- Page-cache/page ownership
- High-order allocation

Do not use `alloc_pages` for:

- A simple small kernel object
- A virtual-only large buffer
- A DMA address without DMA mapping

---

# 5. `kvmalloc` / `kvfree`

`kvmalloc`:

- Tries `kmalloc` first.
- Falls back to `vmalloc`.
- Returns virtual continuity.
- Flexible for large buffers.
- Can use GFP flags.

`kvfree`:

- Frees memory from `kvmalloc`.
- Handles kmalloc or vmalloc allocation.

## When to Use

- Buffer size may vary.
- Large allocation may fail via kmalloc.
- Virtual continuity is required.
- Physical continuity is not required.

`kvmalloc` does not guarantee physical continuity.

---

# 6. `__get_free_pages`

`__get_free_pages`:

- Allocates physical pages.
- Returns kernel virtual address.
- Uses buddy allocator.
- Supports GFP flags.
- Returns order.

It is a lower-level API than `kmalloc`.

---

# 7. GFP Flags

GFP flags control allocation behavior.

| Flag | Meaning |
|---|---|
| `GFP_KERNEL` | Sleepable kernel allocation |
| `GFP_ATOMIC` | No sleep |
| `GFP_DMA` | DMA zone |
| `GFP_DMA32` | 32-bit DMA zone |
| `GFP_HIGHUSER` | User high memory |
| `__GFP_ZERO` | Zero memory |
| `__GFP_COMP` | Compound page |
| `__GFP_NOWARN` | Suppress warning |
| `__GFP_NORETRY` | Don't retry reclaim |

The exact flags change by kernel release.

---

# 8. Physical Versus Virtual Continuity

## Physical Continuity

`alloc_pages(order=2)` returns:

```text
16 KiB contiguous physical pages
```

The PFNs are contiguous.

## Virtual Continuity

`vmalloc` returns:

```text
one contiguous kernel virtual range
```

The physical pages may be:

```text
PFN 100
PFN 900
PFN 42
```

The kernel page tables create virtual continuity.

## `kmalloc`

`kmalloc` usually returns:

- Virtual continuity
- Physical continuity
- Cache/size-class allocation

Large `kmalloc` may have constraints.

---

# 9. DMA Suitability

DMA devices require:

- A DMA address
- Address-width limits
- Physical continuity or SMMU/IOMMU mapping
- Cache coherency policy
- Alignment
- Mapping lifetime

The allocation API is only one part.

Use DMA APIs:

- `dma_alloc_coherent`
- `dma_map_single`
- `dma_map_sg`
- `dma_sync_*`

`kmalloc`/`vmalloc` do not automatically create DMA mappings.

ARM SMMU/IOMMU can translate device IOVA to physical RAM.

---

# 10. ARM Hardware Insight

ARM hardware:

- MMU translates virtual addresses.
- DMA engine uses DMA/bus address.
- SMMU/IOMMU translates device IOVA.
- Cache coherency affects DMA.
- DMA engine may require contiguous physical pages.
- Device address-width may limit physical address.

Linux:

- `kmalloc`/`vmalloc` allocate kernel memory.
- `alloc_pages` allocates physical pages.
- DMA API creates device mappings.
- SMMU/IOMMU mapping is software policy.
- Cache maintenance depends on coherency.

---

# 11. Kernel Module Example

[`examples/09_allocation_api_compare.c`](../examples/09_allocation_api_compare.c)
is a kernel module.

It:

- Allocates 256 bytes with `kmalloc`.
- Allocates 1 MiB with `vmalloc`.
- Allocates order-2 pages with `alloc_pages`.
- Allocates 2 MiB with `kvmalloc`.
- Prints pointers/PFNs.
- Uses `virt_to_phys` for kmalloc.
- Uses `vmalloc_to_page` for vmalloc.
- Uses `page_to_pfn` for alloc_pages.
- Holds allocations until unload.
- Frees with matching APIs.

Build:

```bash
cd examples
make modules
sudo insmod 09_allocation_api_compare.ko
dmesg | tail
sudo rmmod 09_allocation_api_compare
```

Current WSL headers lack complete Kbuild.

---

# 12. Decision Table

| Requirement | API |
|---|---|
| Small kernel object | `kmalloc` |
| Large virtual buffer | `vmalloc` |
| Physical page frames | `alloc_pages` |
| Flexible large buffer | `kvmalloc` |
| DMA coherent buffer | `dma_alloc_coherent` |
| Streaming DMA mapping | `dma_map_*` |
| Device register mapping | `ioremap` |
| Atomic allocation | `GFP_ATOMIC` with suitable API |
| Sleepable allocation | `GFP_KERNEL` |
| Physical continuity | `alloc_pages`/DMA API |
| Virtual continuity | `vmalloc`/`kvmalloc` |

---

# 13. Common Misconceptions

## `vmalloc` Is Physically Contiguous

False. It is virtual continuity.

## `kmalloc` Is Always Physically Contiguous

Usually true for normal sizes, but use DMA API for device requirements.

## `kvmalloc` Guarantees Physical Continuity

False. It tries kmalloc, then vmalloc.

## `alloc_pages` Returns a Kernel Virtual Address

It returns `struct page`. Use page mapping/address APIs.

## `ioremap` Allocates RAM

False. It maps device physical address.

---

# 14. Review Questions

1. What is virtual continuity?
2. What is physical continuity?
3. Why is `vmalloc` not DMA-safe?
4. What does `kvmalloc` try first?
5. What does `alloc_pages(order=3)` allocate?
6. What does `GFP_ATOMIC` mean?
7. Why is `kmalloc` not a DMA API?
8. What does `dma_map_single` do?
9. Why may SMMU allow scattered device mappings?
10. Which API is suitable for a 1 MiB virtual buffer?

---

# 15. Next Topic

Topic 10 — `ioremap`, Device Memory, and DMA Mapping.

After Topic 09:

- Allocation API properties are clear.
- Physical/virtual continuity is clear.
- GFP/atomic/sleep behavior is clear.
- The next topic maps device registers and DMA addresses.
