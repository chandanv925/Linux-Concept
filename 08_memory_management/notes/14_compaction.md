# Topic 14 — Compaction and Fragmentation

## Learning Goal

Understand external/internal fragmentation, movable/unmovable/reclaimable
pages, migration, compaction, high-order allocation, and ARM DMA
contiguity.

---

# 1. Fragmentation

## External Fragmentation

Free pages exist, but no sufficiently large contiguous block exists.

Example:

```text
many free order-0 pages
but no order-3 contiguous block
```

The buddy allocator has free pages, but high-order allocation fails.

## Internal Fragmentation

An allocation uses a larger block than requested.

Example:

```text
request 1 page
allocate order-1 block
use 1 page
2 pages are reserved
```

The buddy allocator trades internal fragmentation for contiguous allocation.

---

# 2. High-Order Allocation

High-order allocation requests:

- 2^n contiguous pages
- A large physical range
- DMA-compatible memory
- Huge-page backing
- Contiguous kernel buffer

Order 3 requests:

```text
2^3 = 8 contiguous pages
```

High-order allocation can fail because:

- No free block
- Fragmentation
- Zone restriction
- DMA address restriction
- Memory pressure
- Migration restrictions

---

# 3. Page Mobility

Linux classifies pages by mobility:

| Type | Meaning |
|---|---|
| Movable | Can migrate |
| Reclaimable | Can reclaim/writeback |
| Unmovable | Cannot migrate |
| Resizable | Special page behavior |

Examples:

- User anonymous pages: movable
- File pages: reclaimable/movable
- Kernel slab pages: often unmovable
- Kernel metadata: unmovable
- DMA buffers: often unmovable
- Huge pages: movable in some configurations

The exact classification changes by kernel release.

---

# 4. Compaction

Compaction creates larger contiguous free blocks.

It:

1. Isolates movable pages.
2. Migrates pages.
3. Creates free blocks.
4. Coalesces buddy blocks.
5. Supports high-order allocation.

Typical flow:

```text
high-order allocation fails
    -> try_to_compact_pages
    -> compact_zone
    -> isolate_migratepages
    -> migrate_pages
    -> isolate_freepages
    -> free/move pages
    -> retry allocation
```

---

# 5. Migration

Page migration:

- Allocates a destination page.
- Copies page content.
- Updates page tables.
- Updates mappings.
- Replaces old page.
- Frees old page.

Migration can:

- Move user page.
- Move file page.
- Move anonymous page.
- Move page across NUMA node.
- Create contiguous free block.

Migration cannot move:

- Unmovable kernel pages.
- Some DMA buffers.
- Pages with unsupported mappings.

---

# 6. Isolation

Compaction isolates:

- Migratable pages
- Free pages

`isolate_migratepages`:

- Finds movable pages.
- Removes them from LRU/migration lists.
- Prepares migration.

`isolate_freepages`:

- Finds free pages.
- Creates destination range.
- Avoids allocation conflicts.

Isolation is software. ARM hardware does not isolate pages.

---

# 7. Compaction Zones

Compaction operates by:

- Zone
- Node
- Migration type
- Order
- Pageblock
- Contiguous range

Zone free lists and migration type affect compaction.

---

# 8. Pageblock

A pageblock is a range of pages used for migration type classification.

It helps:

- Classify movable/unmovable.
- Isolate ranges.
- Compact pages.
- Avoid mixing migration types.

The exact pageblock size changes by architecture/configuration.

---

# 9. ARM Hardware Insight

ARM hardware:

- CPU MMU translates virtual addresses.
- DMA engine uses DMA/bus address.
- SMMU/IOMMU can translate IOVA.
- Cache coherency affects DMA.
- Server ARM NUMA affects migration cost.

Linux:

- Migrates movable pages.
- Updates page tables.
- Creates contiguous free blocks.
- Applies zone/node policy.
- Uses DMA APIs.
- Uses SMMU/IOMMU.

SMMU/IOMMU can reduce physical-contiguity requirements for devices.

---

# 10. DMA Contiguity

Some DMA devices require:

- Contiguous physical pages
- Low physical address
- Alignment
- Address-width limits

Linux:

- Allocates high-order buddy pages.
- Uses compaction.
- Uses DMA APIs.
- Uses bounce buffers.
- Uses SMMU/IOMMU.

Compaction can help, but:

- Unmovable pages block ranges.
- DMA buffers pin pages.
- Kernel metadata may block.
- Memory pressure may be severe.

---

# 11. Safe Observer

[`examples/14_compaction_observe.c`](../examples/14_compaction_observe.c):

- Reads `/proc/buddyinfo`
- Reads `/proc/pagetypeinfo`
- Reads `/proc/vmstat`
- Reads `/proc/zoneinfo`
- Reads `/sys/kernel/mm/compaction`
- Does not write `compact_memory`
- Does not force global compaction

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    14_compaction_observe.c -o 14_compaction_observe
./14_compaction_observe
```

The observer is read-only.

---

# 12. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| Physical layout | RAM/interconnect | Buddy allocator |
| Fragmentation | Hardware sees physical layout | Linux policy |
| Migration | Hardware MMU translates | Linux migrates pages |
| Contiguous DMA | DMA/SMMU hardware | Linux allocation/DMA API |
| Pageblock | Hardware does not know | Linux classification |
| Compaction | Hardware does not compact | Linux migration |
| High-order allocation | Hardware uses PFNs | Linux buddy |
| SMMU IOVA | SMMU hardware | Linux IOMMU mapping |

---

# 13. Common Misconceptions

## Compaction Moves All Pages

False. Only movable/migratable pages.

## Compaction Guarantees High-Order Allocation

False. Unmovable pages and pressure can still block.

## External Fragmentation Is Internal Fragmentation

False. External is large-block absence; internal is unused allocation space.

## SMMU Removes Contiguity Requirements

Not always. Device may require contiguous DMA or IOVA.

## Pageblock Is a Page

False. It is a range used for classification.

---

# 14. Review Questions

1. What is external fragmentation?
2. What is internal fragmentation?
3. What is a movable page?
4. What is a reclaimable page?
5. What is a pageblock?
6. What is isolation?
7. What is migration?
8. What does compaction create?
9. Why may compaction fail?
10. Why can SMMU reduce physical-contiguity requirements?

---

# 15. Next Topic

Topic 15 — Huge Pages and THP.

After Topic 14:

- Fragmentation and high-order allocation are clear.
- Migration/compaction are clear.
- ARM DMA contiguity/SMMU roles are clear.
- The next topic follows huge pages and THP.
