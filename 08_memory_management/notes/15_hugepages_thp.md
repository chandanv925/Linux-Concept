# Topic 15 — Huge Pages and THP

## Learning Goal

Understand explicit huge pages, HugeTLB, transparent huge pages,
PMD/PUD block mappings, contiguous PTE entries, THP collapse/split,
and ARM64 4K/16K/64K granule effects.

---

# 1. Huge Page

A huge page maps a large virtual range with one large page-table entry.

Examples:

- 2 MiB
- 1 GiB
- Architecture-specific sizes
- 32 MiB/512 MiB/1 GiB on ARM64 configurations

The exact sizes depend on:

- Page granule
- Kernel configuration
- Architecture
- HugeTLB support
- Hardware translation-table format

---

# 2. Explicit Huge Pages

Explicit huge pages use HugeTLB:

```c
ptr = mmap(NULL, size,
           PROT_READ | PROT_WRITE,
           MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB,
           -1, 0);
```

HugeTLB:

- Allocates huge-page backing.
- Uses hugetlb pool/reservation.
- Uses explicit size flags.
- Requires configured hugepages.
- Uses huge-page VMA.

Explicit huge pages are Linux policy. ARM hardware performs translation.

---

# 3. Transparent Huge Pages

THP is automatic huge-page promotion.

Linux may:

- Collapse 4K pages into a 2 MiB PMD mapping.
- Split a huge page into 4K pages.
- Use khugepaged.
- Use page-fault collapse.
- Use file/shmem THP.
- Use anonymous THP.

THP is Linux policy. ARM hardware supports block mappings.

---

# 4. PMD/PUD Block Mapping

ARM64 hardware can use:

- PUD block entry
- PMD block entry
- Contiguous PTE entries

A PMD block can map:

- A large range
- A 2 MiB region on 4K granule
- Architecture-specific sizes

A PUD block can map:

- A larger range
- A 1 GiB region on 4K granule

The exact sizes depend on granule/configuration.

---

# 5. Contiguous PTE

ARM64 supports contiguous PTE entries.

Contiguous entries:

- Cover aligned range.
- Reduce TLB pressure.
- Use a contiguous translation-table hint.
- Require alignment.
- Require contiguous physical mapping.

Linux architecture code decides when to create them.

---

# 6. THP Collapse

Collapse:

```text
512 x 4K pages
    -> one 2 MiB PMD mapping
```

Linux:

1. Finds a 2 MiB-aligned range.
2. Checks mappings.
3. Allocates a huge page.
4. Copies/updates content.
5. Updates page tables.
6. Invalidates TLB.
7. Installs PMD mapping.

ARM hardware:

- Uses PMD block mapping.
- Performs translation.
- Uses TLB.

---

# 7. THP Split

Split:

```text
one 2 MiB PMD mapping
    -> 512 x 4K PTE mappings
```

Linux splits when:

- A page is COW.
- A page is swapped.
- A mapping changes.
- `mprotect` changes part.
- `madvise(MADV_NOHUGEPAGE)`.
- A device requires 4K mapping.
- A filesystem/driver requires split.

Split is software policy. ARM hardware translates resulting PTEs.

---

# 8. 4K/16K/64K Granule

ARM64 page granule affects huge-page sizes.

| Granule | 4K page | 16K page | 64K page |
|---|---:|---:|---:|
| 4K | 4K | N/A | N/A |
| 16K | N/A | 16K | N/A |
| 64K | N/A | N/A | 64K |

The selected granule changes:

- Table index widths
- Page-table depth
- Block mapping sizes
- Huge-page sizes
- TLB coverage
- HugeTLB support

Linux kernel configuration selects granule.

---

# 9. HugeTLB Reservation

HugeTLB uses a pool/reservation.

`/proc/meminfo` fields:

- `HugePages_Total`
- `HugePages_Free`
- `HugePages_Rsvd`
- `HugePages_Surp`
- `Hugepagesize`

HugeTLB allocation can fail if:

- Pool empty
- Reservation unavailable
- Size unsupported
- Alignment wrong
- NUMA policy mismatch

---

# 10. THP Policy

`/sys/kernel/mm/transparent_hugepage/enabled`:

- `always`
- `madvise`
- `never`

`/sys/kernel/mm/transparent_hugepage/defrag`:

- Defrag policy
- Khugepaged behavior
- Allocation fallback

`/sys/kernel/mm/transparent_hugepage/shmem_enabled`:

- Shared-memory THP policy

The exact sysfs values vary by kernel.

---

# 11. ARM Hardware Insight

ARM hardware:

- MMU uses block mappings.
- Contiguous PTE entries reduce TLB pressure.
- TLB caches large mappings.
- 4K/16K/64K granule changes table format.
- Hardware supports configured block sizes.

Linux:

- Chooses HugeTLB/THP policy.
- Allocates huge pages.
- Creates PMD/PUD mappings.
- Splits/collapses pages.
- Invalidates TLB.
- Applies NUMA policy.

---

# 12. Observer/Experiment

[`examples/15_hugepage_thp.c`](../examples/15_hugepage_thp.c):

- Reads `/proc/meminfo` hugepage fields
- Reads THP sysfs
- Detects page size
- Uses `mmap` 2 MiB anonymous range
- Optional `--thp`
- Uses `madvise(MADV_HUGEPAGE)`
- Touches every page
- Uses `mincore`
- Uses `madvise(MADV_NOHUGEPAGE)`
- Uses `MADV_DONTNEED`

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    15_hugepage_thp.c -o 15_hugepage_thp
./15_hugepage_thp
./15_hugepage_thp --thp
```

`--thp` requests THP policy but cannot prove a 2 MiB mapping.

---

# 13. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| Huge page | MMU block mapping | Linux allocation/policy |
| THP | Hardware uses block mapping | Linux collapse/split |
| Contiguous PTE | Hardware uses | Linux creates |
| 4K/16K/64K | Hardware supports selected granule | Kernel config selects |
| HugeTLB | Hardware translates | Linux pool/reservation |
| TLB | Hardware caches | Linux invalidates |
| Khugepaged | Hardware does not run | Linux thread |
| NUMA huge page | Hardware memory topology | Linux node policy |

---

# 14. Common Misconceptions

## THP Guarantees 2 MiB Mapping

False. THP policy may collapse, split, or fail.

## Huge Page Is Always Faster

False. It can reduce TLB misses but increase fragmentation/latency.

## HugeTLB Is THP

False. HugeTLB is explicit huge-page allocation.

## ARM64 Always Uses 2 MiB THP

False. Granule/configuration affects sizes.

## Contiguous PTE Is a Huge Page

False. It is a contiguous-entry optimization.

---

# 15. Review Questions

1. What is explicit huge page?
2. What is HugeTLB?
3. What is THP?
4. What is PMD block mapping?
5. What is PUD block mapping?
6. What is contiguous PTE?
7. What is THP collapse?
8. What is THP split?
9. How does granule affect huge pages?
10. Why is THP not guaranteed?

---

# 16. Next Topic

Topic 16 — KSM.

After Topic 15:

- HugeTLB/THP are clear.
- ARM block/contiguous PTE roles are clear.
- 4K/16K/64K granule effects are clear.
- The next topic follows KSM identical-page sharing.
