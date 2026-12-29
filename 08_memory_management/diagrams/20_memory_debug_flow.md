# Topic 20 — Memory Debug/Profiling Flow Diagram

## Observation

```mermaid
flowchart TD
    WORKLOAD[Memory Workload] --> PROC[procfs/sysfs]
    WORKLOAD --> PERF[perf]
    WORKLOAD --> FTRACE[ftrace]
    WORKLOAD --> BPF[BPF]
    PROC --> COUNTERS[Memory counters]
    PERF --> CPU[CPU/cache/NUMA]
    FTRACE --> EVENTS[Kernel events]
    BPF --> TRACE[Custom trace]
```

## Bug Analysis

```mermaid
flowchart TD
    BUG[Memory Bug] --> TYPE{Bug type}
    TYPE -->|Bounds/UAF| KASAN[KASAN]
    TYPE -->|Sampled bounds/UAF| KFENCE[KFENCE]
    TYPE -->|Uninitialized| KMSAN[KMSAN]
    TYPE -->|Lock| LOCKDEP[Lockdep]
    TYPE -->|Leak| OWNER[Page-owner/SLUB]
    TYPE -->|OOM| OOM[OOM logs/events]
    KASAN --> STACK[Stack/source]
    KFENCE --> STACK
    KMSAN --> STACK
    LOCKDEP --> STACK
    OWNER --> STACK
    OOM --> STACK
```

## ARM Profiling

```mermaid
flowchart TD
    ARM[ARM64 System] --> CACHE[Cache misses]
    ARM --> NUMA[NUMA remote access]
    ARM --> TLB[TLB misses]
    ARM --> DMA[DMA/SMMU]
    ARM --> GRANULE[Page granule]
    CACHE --> PERF[perf]
    NUMA --> PERF
    TLB --> PERF
    DMA --> BPF[BPF/ftrace]
    GRANULE --> PROC[procfs/sysfs]
```
