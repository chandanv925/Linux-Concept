# Topic 12 — Reclaim, LRU, and Writeback

## Learning Goal

Understand Linux memory reclaim, kswapd/direct reclaim, active/inactive
LRU, folio reference/refault, writeback, dirty throttling, watermarks,
and ARM memory-pressure effects.

---

# 1. Why Reclaim?

Linux may need free memory:

- New allocation
- Page fault
- DMA allocation
- Huge-page allocation
- Memory cgroup limit
- NUMA pressure
- File page cache growth
- Anonymous page growth

Reclaim selects pages that can be freed or written back.

ARM hardware:

- Provides physical RAM.
- Does not decide reclaim.
- DMA buffers may pin memory.
- Cache hardware affects locality.

Linux software:

- Tracks page usage.
- Selects reclaim candidates.
- Writes dirty pages.
- Drops clean file pages.
- Swaps anonymous pages.
- Wakes kswapd.

---

# 2. Direct Reclaim and kswapd

## Direct Reclaim

Direct reclaim occurs in the allocation/fault path.

```text
allocation request
    -> no free page
    -> direct reclaim
    -> reclaim pages
    -> retry allocation
```

It can cause allocation latency.

## kswapd

kswapd is a kernel thread.

```text
zone free below watermark
    -> wake kswapd
    -> balance_pgdat
    -> reclaim pages
    -> restore watermarks
```

kswapd performs background reclaim.

---

# 3. Watermarks

Zone watermarks:

- Min
- Low
- High
- Promoted/free

Behavior:

- Min: severe pressure
- Low: wake kswapd
- High: stop reclaim

The exact watermarks vary by kernel.

---

# 4. LRU

LRU means least recently used.

Linux tracks:

- Active/inactive anonymous pages
- Active/inactive file pages
- Reclaimable pages
- Unreclaimable pages

The LRU is a software policy. ARM hardware does not maintain Linux LRU.

## Active/Inactive

Inactive:

- Candidate for reclaim
- Less recently referenced

Active:

- Protected from immediate reclaim
- Frequently referenced

Linux promotes/demotes pages based on reference activity.

---

# 5. Folio Reference and Refault

Linux uses folio/page reference information.

Reference:

- Page accessed
- PTE access flag
- CPU access
- Page referenced

Refault:

- A reclaimed page is accessed again.
- Linux detects refault.
- Reclaim policy can adjust.

Refault can indicate:

- Too aggressive reclaim
- Working-set change
- Thrashing
- Incorrect policy

---

# 6. Reclaim Candidate Selection

Typical flow:

```text
shrink_node
    -> shrink_lruvec
    -> shrink_folio_list
    -> page referenced?
    -> page dirty?
    -> page mapped?
    -> page locked?
    -> reclaim or keep
```

Linux checks:

- Referenced/accessed
- Dirty
- Mapped
- Locked
- Anonymous/file
- Swapability
- Cgroup charge
- Node/zone
- Migration type

---

# 7. File Page Reclaim

Clean file page:

- Drop page cache page.
- Reclaim physical page.
- Reload from storage on fault.

Dirty file page:

- Writeback.
- Wait for clean.
- Then reclaim.

File page can be:

- Page cache
- Mapped
- Shared
- Dirty
- Locked

---

# 8. Anonymous Page Reclaim

Anonymous page:

- No file backing.
- Reclaim requires swap/zswap.
- Swap-out writes page.
- Swap entry replaces PTE.
- Swap-in reloads page.

If swap is disabled:

- Anonymous pages are not reclaimable by swap.
- Memory pressure can cause OOM.

---

# 9. Writeback

Writeback writes dirty file pages to storage.

Linux:

- Marks dirty page.
- Wakes writeback threads.
- Writes storage.
- Clears dirty state.
- Updates filesystem metadata.

Writeback is software policy. ARM hardware does not decide dirty state.

---

# 10. Dirty Throttling

Dirty throttling prevents:

- Unlimited dirty page growth.
- Writeback starvation.
- Memory pressure.
- Latency spikes.

Linux:

- Tracks dirty pages.
- Applies ratios/bytes.
- Throttles writers.
- Wakes background writeback.
- Applies cgroup limits.

---

# 11. Reclaim and Memory Cgroups

Memory cgroup limit:

```text
memory.current > memory.max
    -> cgroup reclaim
    -> reclaim pages charged to cgroup
    -> OOM if unable
```

Cgroup reclaim:

- Uses cgroup page ownership.
- Applies cgroup limits.
- Can invoke cgroup OOM.

---

# 12. ARM Hardware Insight

ARM hardware:

- Memory controller provides RAM.
- DMA buffers may be pinned.
- SMMU/IOMMU may map device memory.
- Cache hardware affects locality.
- Server ARM NUMA affects reclaim latency.

Linux:

- Tracks reclaimable pages.
- Applies LRU.
- Reclaims file/anonymous pages.
- Performs writeback.
- Applies cgroup policy.
- Wakes kswapd.

---

# 13. Safe Observer

[`examples/12_reclaim_observe.c`](../examples/12_reclaim_observe.c):

- Reads `/proc/meminfo`
- Reads `/proc/vmstat`
- Reads `/proc/zoneinfo`
- Reads `/proc/self/smaps_rollup`
- Allocates 64 MiB anonymous mmap
- Touches pages
- Prints RSS before/after
- Uses `MADV_DONTNEED`
- Does not force global reclaim

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    12_reclaim_observe.c -o 12_reclaim_observe
./12_reclaim_observe
```

The program does not intentionally cause OOM or global reclaim.

---

# 14. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| Memory pressure | Hardware supplies RAM | Linux watermark/reclaim |
| Reclaim candidate | Hardware does not choose | Linux LRU |
| Active/inactive | Hardware does not know | Linux LRU |
| Refault | Hardware raises access | Linux refault accounting |
| Dirty page | Hardware cache state | Linux dirty flags/writeback |
| Swap | Hardware does not swap | Linux swap policy |
| kswapd | Hardware does not run | Linux kernel thread |
| Cgroup limit | Hardware does not know | Linux cgroup reclaim |

---

# 15. Common Misconceptions

## kswapd Is the Only Reclaim

False. Direct reclaim also occurs.

## LRU Is a Hardware Cache

False. Linux LRU is software policy.

## Dirty Page Can Be Dropped

False. Dirty file page must be written back.

## Reclaim Always Uses Swap

False. Clean file pages can be dropped.

## Refault Means Disk I/O

Not necessarily. It means a reclaimed page was accessed again.

---

# 16. Review Questions

1. What is direct reclaim?
2. What is kswapd?
3. What are zone watermarks?
4. What is active/inactive LRU?
5. What is refault?
6. What is a dirty page?
7. What is writeback?
8. What is dirty throttling?
9. What happens to clean file page?
10. What happens to anonymous page without swap?

---

# 17. Next Topic

Topic 13 — Swapping and zswap.

After Topic 12:

- Reclaim/direct/kswapd are clear.
- LRU/refault/writeback are clear.
- The next topic follows anonymous page swap-out/swap-in and zswap.
