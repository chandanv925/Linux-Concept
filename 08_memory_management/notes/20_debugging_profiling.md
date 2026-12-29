# Topic 20 — Debugging, Profiling, and Review

## Learning Goal

Integrate memory analysis tools and source traces:

- procfs/sysfs counters
- perf
- ftrace
- BPF
- KASAN
- KFENCE
- KMSAN
- Lockdep
- Page-owner
- SLUB debug
- OOM logs
- Memory leak analysis
- ARM cache/NUMA/DMA effects

---

# 1. Procfs/Sysfs

Primary interfaces:

| Interface | Purpose |
|---|---|
| `/proc/meminfo` | Global memory counters |
| `/proc/vmstat` | VM counters |
| `/proc/zoneinfo` | Zone free/watermark |
| `/proc/buddyinfo` | Buddy free blocks |
| `/proc/pagetypeinfo` | Page migration types |
| `/proc/self/maps` | Virtual mappings |
| `/proc/self/smaps` | Detailed mapping RSS/PSS |
| `/proc/self/smaps_rollup` | Process summary |
| `/proc/self/pagemap` | PFN/swap/present |
| `/proc/self/numa_maps` | NUMA mapping |
| `/proc/<pid>/status` | RSS/Swap/Threads |
| `/proc/<pid>/oom_score` | OOM score |
| `/proc/<pid>/oom_score_adj` | OOM adjustment |
| `/proc/swaps` | Swap devices |

Use:

- Baseline before experiment.
- Same kernel version.
- Same workload.
- Same CPU affinity.
- Same NUMA policy.
- Same cgroup.
- Same swap/zswap.

---

# 2. Perf

Perf can profile:

- Page faults
- CPU cycles
- Cache misses
- Memory loads/stores
- Allocation
- Context switches
- NUMA misses
- Scheduler latency

Examples:

```bash
sudo perf record -e page-faults -a sleep 10
sudo perf report

sudo perf stat -e cycles,instructions,cache-misses,page-faults \
    ./workload
```

Perf event names vary by kernel/CPU.

ARM:

- Cache-miss events.
- Memory bandwidth.
- NUMA remote access.
- SMMU/IOMMU overhead.
- DMA latency.

---

# 3. Ftrace

Ftrace tracepoints:

- `page_fault`
- `kmem_alloc`
- `kmem_free`
- `mm_page_alloc`
- `mm_page_free`
- `vmscan`
- `compaction`
- `migration`
- `swap`
- `page_cache`

Exact event names vary.

Use:

```bash
sudo trace-cmd record -e page_fault -e kmem_alloc -e vmscan:* \
    ./workload
sudo trace-cmd report
```

Ftrace is Linux software tracing. ARM hardware performs fault/MMU.

---

# 4. BPF

BPF can attach:

- Kprobes
- Kretprobes
- Tracepoints
- Uprobes
- Perf events

Use BPF to:

- Count page faults.
- Trace allocation.
- Trace reclaim.
- Trace swap-in.
- Trace DMA mapping.
- Trace SMMU/IOMMU.
- Sample memory latency.

BPF is Linux software. ARM hardware still performs CPU/MMU/DMA.

---

# 5. KASAN

KASAN:

- Detects out-of-bounds.
- Detects use-after-free.
- Uses shadow memory.
- Increases memory/CPU cost.
- Is debugging/testing.

ARM64:

- Uses ARM64 KASAN shadow.
- Uses kernel address layout.
- May affect KASLR.

---

# 6. KFENCE

KFENCE:

- Sampling-based.
- Uses guard pages.
- Detects bounds/use-after-free.
- Lower overhead than KASAN.
- Sampling misses bugs.

ARM64:

- MMU guard fault raises.
- Linux reports.

---

# 7. KMSAN

KMSAN:

- Detects uninitialized memory.
- Uses shadow state.
- Instrumentation.
- Debug/testing.

ARM hardware:

- Executes instructions.
- MMU translates.
- Does not detect uninitialized memory.

---

# 8. Lockdep

Lockdep detects:

- Lock inversion.
- Invalid lock context.
- Recursive locks.
- Deadlock cycles.

Memory subsystem:

- Allocator locks.
- Page-table locks.
- Reclaim locks.
- Cgroup locks.
- IOMMU locks.

Lockdep is Linux software.

---

# 9. Page-Owner

Page-owner tracks:

- Allocation stack.
- Page owner.
- Allocation flags.
- Page lifetime.

Use:

- Leak analysis.
- Allocation source.
- Page fragmentation.
- Unexpected page retention.

Page-owner can increase memory/CPU overhead.

---

# 10. SLUB Debug

SLUB debug:

- Redzones
- Poison
- Store tracking
- Object validation
- Cache metadata

Use:

- UAF detection.
- Out-of-bounds.
- Double-free.
- Invalid free.
- Object corruption.

---

# 11. OOM Logs

OOM log:

- `oom-kill`
- Process name/PID
- RSS
- PSS
- Swap
- Cgroup
- OOM score
- OOM victim
- Memory limits

Use:

- Cgroup events.
- `dmesg`.
- Kernel log.
- `memory.events`.
- `/proc/<pid>/oom_score`.

---

# 12. Memory Leak Analysis

Leak analysis:

1. Reproduce.
2. Record baseline.
3. Run workload.
4. Record memory counters.
5. Inspect `/proc/<pid>/smaps`.
6. Inspect `/proc/meminfo`.
7. Inspect SLUB.
8. Inspect page-owner.
9. Inspect KASAN/KFENCE.
10. Compare allocations/frees.
11. Trace allocation stack.

Do not assume RSS equals leak.

---

# 13. ARM-Specific Profiling

ARM:

- Cache misses.
- Cache-line false sharing.
- NUMA remote access.
- DMA/SMMU overhead.
- Page granule.
- TLB misses.
- Contiguous PTE.
- Huge-page split.
- SMMU stream-ID mapping.
- Memory-controller bandwidth.
- SoC interconnect latency.

Use:

- Perf cache events.
- Ftrace MMU faults.
- BPF SMMU/DMA.
- `/proc/zoneinfo`.
- `/sys/devices/system/node`.
- `/proc/iomem`.
- `/proc/interrupts`.

---

# 14. Safe Memory Probe

[`examples/20_memory_probe.c`](../examples/20_memory_probe.c):

- Reads `/proc/meminfo`
- Reads `/proc/vmstat`
- Reads `/proc/zoneinfo`
- Reads `/proc/buddyinfo`
- Reads `/proc/self/smaps_rollup`
- Reads `/proc/self/status`
- Allocates 64 MiB anonymous mmap
- Touches pages
- Prints RSS/PSS
- Uses `MADV_DONTNEED`
- Does not force global reclaim
- Does not trigger OOM

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    20_memory_probe.c -o 20_memory_probe
./20_memory_probe
```

---

# 15. Final Review Checklist

Before completing memory management:

- Explain virtual/physical/DMA/IOVA.
- Explain ARM64 MMU/TTBR0/TTBR1/ASID/TLB.
- Explain PGD/P4D/PUD/PMD/PTE.
- Trace a page fault.
- Explain demand paging/COW/swap/file fault.
- Explain buddy allocator order/split/coalesce.
- Explain zones/NUMA.
- Explain SLUB/kmalloc.
- Choose allocation API.
- Explain ioremap/DMA/SMMU.
- Explain page cache/writeback.
- Explain reclaim/LRU.
- Explain swap/zswap.
- Explain compaction.
- Explain hugepages/THP.
- Explain KSM.
- Explain cgroup memory.
- Explain OOM.
- Explain XN/PXN/PAN/KASLR/KASAN/KFENCE/KMSAN.
- Use perf/ftrace/BPF.
- Distinguish hardware from Linux software.
- Identify ARM-specific behavior.

---

# 16. Final Hardware/Software Matrix

| Topic | ARM hardware | Linux software |
|---|---|---|
| Translation | MMU/TLB | Page tables/VMA |
| Fault | CPU/MMU raises | Linux fault handler |
| Allocation | RAM/DMA hardware | Buddy/SLUB |
| Zones/NUMA | Memory topology | Linux zone/node policy |
| DMA | DMA/SMMU | DMA API/IOMMU |
| Page cache | Cache hardware | Linux page cache |
| Reclaim | Hardware supplies RAM | Linux LRU/reclaim |
| Swap | Storage controller | Linux swap/zswap |
| Compaction | Hardware uses PFNs | Linux migration |
| Huge page | MMU block mapping | Linux THP/HugeTLB |
| KSM | MMU/COW fault | Linux scan/merge |
| Cgroup | Hardware does not know | Linux charge/limit |
| OOM | Hardware does not choose | Linux victim |
| Protection | MMU/PAN/PXN/XN | Linux PTE policy |
| Debug | CPU/cache hardware | Linux KASAN/perf/BPF |

---

# 17. Module Complete

Memory-management module complete after Topic 20.

The repository now has:

- 20 detailed topic notes
- 20 diagrams
- 20 code/example files
- Function/source reference map
- ARM hardware/software boundary
- Controlled experiments
- Review questions

The next repository module is:

`09_system_calls_and_user_kernel_boundary/`
