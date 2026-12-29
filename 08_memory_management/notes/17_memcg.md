# Topic 17 — Memory Cgroups

## Learning Goal

Understand cgroup v2 memory accounting, charge/uncharge, `memory.current`,
`memory.max`, `memory.high`, `memory.min`, `memory.low`, `memory.events`,
swap accounting, reclaim, and cgroup OOM.

---

# 1. What Is a Memory Cgroup?

A memory cgroup controls/records memory use for a process hierarchy.

It:

- Charges pages to cgroup.
- Uncharges pages.
- Applies limits.
- Triggers reclaim.
- Reports events.
- Can invoke cgroup OOM.
- Tracks swap.
- Applies protection.

The cgroup hierarchy is Linux software. ARM hardware does not know cgroups.

---

# 2. Cgroup v1 and v2

## Cgroup v1

Memory controller:

```text
/sys/fs/cgroup/memory/<group>
```

Files:

- `memory.limit_in_bytes`
- `memory.usage_in_bytes`
- `memory.stat`
- `memory.failcnt`
- `memory.memsw.limit_in_bytes`

## Cgroup v2

Unified hierarchy:

```text
/sys/fs/cgroup/<group>
```

Files:

- `memory.current`
- `memory.max`
- `memory.high`
- `memory.min`
- `memory.low`
- `memory.swap.current`
- `memory.swap.max`
- `memory.events`
- `memory.stat`

The exact mount and path vary.

---

# 3. Charge and Uncharge

Linux charges a page to cgroup:

```text
page allocated
    -> page ownership
    -> mem_cgroup_charge
    -> cgroup memory.current increases
```

Linux uncharges:

```text
page freed
    -> mem_cgroup_uncharge
    -> cgroup memory.current decreases
```

Charge can occur for:

- Anonymous page
- File page
- Page cache
- Kernel memory
- Swap
- Page-table page
- Shared memory

Charge ownership is Linux software.

---

# 4. `memory.current`

`memory.current` is current cgroup memory use.

It includes:

- Anonymous memory
- File cache
- Kernel memory
- Page tables
- Shared memory
- Other charged pages

The exact accounting varies by kernel/configuration.

---

# 5. `memory.max`

`memory.max` is hard limit.

When exceeded:

- Cgroup reclaim.
- Allocation may fail.
- Cgroup OOM.
- Process killed.

`memory.max=max` means no limit.

---

# 6. `memory.high`

`memory.high` is throttling limit.

When exceeded:

- Reclaim.
- Allocation throttling.
- Process slowdown.
- No immediate OOM necessarily.

`memory.high` is softer than `memory.max`.

---

# 7. `memory.min` and `memory.low`

## `memory.min`

Hard protection:

- Memory cannot be reclaimed under normal pressure.
- Protected from other cgroups.

## `memory.low`

Best-effort protection:

- Memory is protected if possible.
- Not a hard guarantee.

Protection depends on:

- Hierarchy
- Parent/child
- Available memory
- Reclaim state

---

# 8. `memory.events`

Typical events:

| Event | Meaning |
|---|---|
| `low` | Below low protection |
| `high` | High limit exceeded |
| `max` | Max limit exceeded |
| `oom` | Cgroup OOM occurred |
| `oom_kill` | Process killed |
| `oom_group_kill` | OOM group kill |

The exact event names vary.

`memory.events` is the primary diagnostic interface.

---

# 9. Swap Accounting

Memory cgroup can track:

- `memory.swap.current`
- `memory.swap.max`
- Swap usage
- zswap behavior
- Swap cache

`memory.swap.max=max` means no swap limit.

Swap accounting is Linux software.

---

# 10. Cgroup Reclaim

When limit exceeded:

```text
memory.current > memory.high/max
    -> cgroup reclaim
    -> shrink charged pages
    -> reclaim file/anonymous
    -> swap/zswap
    -> reduce memory.current
```

If reclaim fails:

```text
OOM
    -> select victim
    -> kill
```

---

# 11. Page Ownership

Shared pages:

- One physical page can be mapped by multiple cgroups.
- Charge ownership is complex.
- Page cache sharing affects accounting.
- KSM shared pages affect ownership.
- Cgroup charge migration may occur.

Linux tracks:

- Page owner
- Reverse mapping
- Cgroup charge
- Page sharing

The hardware MMU maps PFN. Linux decides cgroup ownership.

---

# 12. ARM Hardware Insight

ARM hardware:

- Supplies RAM.
- MMU maps physical pages.
- SMMU/IOMMU maps device IOVA.
- DMA buffers may be pinned.
- NUMA topology affects reclaim.

Linux:

- Charges pages to cgroup.
- Applies limits.
- Reclaims.
- Applies swap/zswap.
- Reports events.
- Kills OOM victim.

ARM hardware does not know cgroup hierarchy.

---

# 13. Observer

[`examples/17_memcg_limit.c`](../examples/17_memcg_limit.c):

- Reads `/proc/self/cgroup`
- Parses cgroup v2 path
- Reads `memory.current`
- Reads `memory.max`
- Reads `memory.high`
- Reads `memory.min`
- Reads `memory.low`
- Reads `memory.swap.current`
- Reads `memory.swap.max`
- Reads `memory.events`
- Optional `--alloc`
- Allocates 64 MiB anonymous mmap
- Touches pages
- Prints memory.current before/after

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    17_memcg_limit.c -o 17_memcg_limit
./17_memcg_limit
./17_memcg_limit --alloc
```

`--alloc` can trigger cgroup limit/OOM. Use only in a disposable VM or
container with understood limits.

---

# 14. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| RAM | Memory controller | Cgroup charge |
| Page ownership | Hardware maps PFN | Linux cgroup charge |
| Limit | Hardware does not know | Cgroup max/high |
| Reclaim | Hardware does not decide | Cgroup reclaim |
| OOM | Hardware does not choose | Cgroup OOM |
| Swap | Storage controller | Cgroup swap account |
| NUMA | Hardware topology | Cgroup/NUMA policy |
| DMA buffer | DMA/SMMU | Cgroup charge/policy |

---

# 15. Common Misconceptions

## Cgroup Limit Is Hardware

False. Cgroup limit is Linux software.

## `memory.max` Is Always a Hard Kill

It triggers reclaim and OOM if unable.

## `memory.high` Is a Hard Limit

False. It is throttling/protection limit.

## `memory.current` Equals RSS

False. It includes more charge types.

## Cgroup OOM Always Kills the Entire Group

False. OOM group kill is configuration-dependent.

---

# 16. Review Questions

1. What is cgroup v2 memory.current?
2. What is memory.max?
3. What is memory.high?
4. What is memory.min?
5. What is memory.low?
6. What is memory.events?
7. What is charge/uncharge?
8. What is swap accounting?
9. What happens when cgroup reclaim fails?
10. Who decides cgroup OOM victim?

---

# 17. Next Topic

Topic 18 — OOM Killer.

After Topic 17:

- Cgroup charge/limit/reclaim are clear.
- memory.events and swap accounting are clear.
- The next topic follows global/cgroup OOM victim selection.
