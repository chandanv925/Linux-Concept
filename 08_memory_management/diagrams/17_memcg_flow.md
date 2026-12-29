# Topic 17 — Memory Cgroup Flow Diagram

## Charge

```mermaid
flowchart TD
    PAGE[Physical Page] --> OWNER{Page owner}
    OWNER --> CGROUP[Memory Cgroup]
    CGROUP --> CHARGE[mem_cgroup_charge]
    CHARGE --> CURRENT[memory.current]
```

## Limit/Reclaim/OOM

```mermaid
flowchart TD
    CURRENT[memory.current] --> LIMIT{Limit exceeded?}
    LIMIT -->|memory.high| THROTTLE[Reclaim/throttle]
    LIMIT -->|memory.max| HARD[Reclaim/hard limit]
    THROTTLE --> EVENTS[memory.events high]
    HARD --> EVENTS2[memory.events max]
    THROTTLE --> RECLAIM[Cgroup reclaim]
    HARD --> RECLAIM
    RECLAIM --> OK{Memory freed?}
    OK -->|Yes| CONTINUE[Continue]
    OK -->|No| OOM[Cgroup OOM]
    OOM --> KILL[OOM kill]
```

## Swap Account

```mermaid
flowchart TD
    ANON[Anonymous Page] --> SWAP[Swap/zswap]
    SWAP --> ACCOUNT[memory.swap.current]
    ACCOUNT --> LIMIT[memory.swap.max]
```
