# Topic 16 — KSM

## Learning Goal

Understand KSM identical-page scanning, stable/unstable trees,
page merge, copy-on-write, `MADV_MERGEABLE`, and ARM MMU/PTE/TLB behavior.

---

# 1. What Is KSM?

KSM means Kernel Same-page Merging.

KSM:

- Scans anonymous pages.
- Compares page contents.
- Merges identical pages.
- Uses copy-on-write.
- Saves physical RAM.
- Uses CPU for scanning/comparison.

KSM is Linux software policy.

ARM hardware:

- Performs MMU translation.
- Enforces PTE permissions.
- Raises COW fault.
- Uses TLB/ASID.

ARM hardware does not scan pages or decide KSM sharing.

---

# 2. Stable and Unstable Trees

KSM uses:

- Stable tree
- Unstable tree

## Stable Tree

The stable tree contains pages already merged/shared.

It is used to:

- Find identical pages.
- Maintain shared page state.
- Compare new pages.

## Unstable Tree

The unstable tree contains candidates.

It is used to:

- Hash page contents.
- Find potential matches.
- Promote stable candidates.

The exact tree implementation changes by kernel release.

---

# 3. Page Scan

KSM scan thread:

```text
scan pages
    -> compute hash/checksum
    -> lookup unstable/stable tree
    -> compare page content
    -> merge identical pages
```

KSM scans:

- `MADV_MERGEABLE` ranges
- Anonymous pages
- Shared/private pages
- Pages with suitable flags

KSM may skip:

- Huge pages
- Unmergeable ranges
- Pages with unsuitable mapping
- Pages with active locks

---

# 4. Merge

When two pages are identical:

1. KSM finds a match.
2. KSM selects a stable page.
3. KSM write-protects both mappings.
4. KSM maps both virtual addresses to same physical page.
5. KSM records sharing.

The physical page is shared.

The virtual addresses remain separate.

---

# 5. Copy-on-Write

If a process writes a KSM-shared page:

```text
write shared page
    -> ARM64 write permission fault
    -> Linux COW handler
    -> allocate private page
    -> copy shared content
    -> install private PTE
    -> retry write
```

The hardware raises the fault.

Linux performs COW.

The other process keeps the shared page.

---

# 6. `MADV_MERGEABLE`

User space marks a range:

```c
madvise(ptr, size, MADV_MERGEABLE);
```

KSM scans only/mostly mergeable ranges.

`MADV_UNMERGEABLE` removes mergeability.

KSM may:

- Split shared pages.
- Stop scanning range.
- Remove KSM ownership.

---

# 7. KSM Policy

KSM sysfs:

- `/sys/kernel/mm/ksm/run`
- `/sys/kernel/mm/ksm/sleep_millisecs`
- `/sys/kernel/mm/ksm/pages_to_scan`
- `/sys/kernel/mm/ksm/pages_shared`
- `/sys/kernel/mm/ksm/pages_sharing`
- `/sys/kernel/mm/ksm/pages_unshared`
- `/sys/kernel/mm/ksm/pages_volatile`
- `/sys/kernel/mm/ksm/full_scans`

Exact fields vary by kernel.

`run=0` stops KSM scanning.

`run=1` enables.

---

# 8. CPU and Memory Tradeoff

KSM saves physical RAM.

Costs:

- CPU scanning
- Hash calculation
- Page comparison
- Lock contention
- COW faults
- Memory metadata

KSM is useful for:

- Many identical VMs
- Similar containers
- Duplicate libraries/data
- Memory overcommit

KSM can hurt:

- Latency-sensitive workloads
- High-churn pages
- Unique pages
- CPU-constrained systems

---

# 9. ARM Hardware Insight

ARM hardware:

- MMU translates virtual addresses.
- PTE permissions enforce write-protection.
- COW fault raises exception.
- TLB caches translations.
- ASID identifies user address space.
- Cache hardware caches shared pages.

Linux:

- Scans pages.
- Hashes/compares.
- Merges pages.
- Sets PTE write-protection.
- Handles COW.
- Invalidates TLB.
- Tracks sharing.

---

# 10. Observer/Experiment

[`examples/16_ksm_share.c`](../examples/16_ksm_share.c):

- Reads KSM sysfs
- Optional `--ksm`
- Creates two 2 MiB anonymous mappings
- Fills identical contents
- Uses `MADV_MERGEABLE`
- Sleeps for KSM scan
- Reads KSM counters
- Writes one mapping
- Uses `MADV_UNMERGEABLE`

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    16_ksm_share.c -o 16_ksm_share
./16_ksm_share
./16_ksm_share --ksm
```

`--ksm` requests mergeability. It cannot prove pages merged if KSM run is
disabled or the pages do not match.

---

# 11. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| Page scan | Hardware does not scan | Linux KSM |
| Hash/compare | CPU executes | Linux KSM |
| Merge | Hardware does not merge | Linux KSM |
| COW fault | ARM MMU raises | Linux COW handler |
| PTE write-protect | MMU enforces | Linux sets PTE |
| TLB | Hardware caches | Linux invalidates |
| ASID | MMU uses | Linux context |
| Shared page | Hardware maps PFN | Linux KSM policy |

---

# 12. Common Misconceptions

## KSM Is a Hardware Feature

False. KSM is Linux software.

## KSM Merges All Identical Pages

False. Only mergeable candidates and suitable mappings.

## KSM Merge Is Permanent

False. Writes cause COW split.

## KSM Always Saves Memory

False. CPU and metadata costs can outweigh savings.

## MADV_MERGEABLE Forces Merge

False. It enables candidate scanning.

---

# 13. Review Questions

1. What is KSM?
2. What is stable tree?
3. What is unstable tree?
4. What does `MADV_MERGEABLE` do?
5. What happens on KSM COW write?
6. Why is KSM CPU cost?
7. What is pages_shared?
8. What is pages_sharing?
9. Who raises COW fault?
10. Who decides KSM policy?

---

# 14. Next Topic

Topic 17 — Memory Cgroups.

After Topic 16:

- KSM stable/unstable/merge/COW are clear.
- ARM MMU/PTE/TLB roles are clear.
- The next topic follows memory cgroup accounting and limits.
