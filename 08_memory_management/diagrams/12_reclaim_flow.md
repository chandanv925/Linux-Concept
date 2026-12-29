# Topic 12 — Reclaim Flow Diagram

## Reclaim Entry

```mermaid
flowchart TD
    PRESSURE[Memory Pressure] --> SOURCE{Source}
    SOURCE -->|Allocation| DIRECT[Direct Reclaim]
    SOURCE -->|Watermark| KSWAPD[kswapd]
    SOURCE -->|Cgroup limit| CGROUP[Cgroup Reclaim]
    DIRECT --> NODE[shrink_node]
    KSWAPD --> NODE
    CGROUP --> NODE
    NODE --> LRU[shrink_lruvec]
    LRU --> LIST[shrink_folio_list]
```

## Folio Decision

```mermaid
flowchart TD
    FOLIO[Candidate Folio] --> REF{Referenced?}
    REF -->|Yes| KEEP[Keep/promote]
    REF -->|No| DIRTY{Dirty?}
    DIRTY -->|Yes| WRITE[Writeback]
    DIRTY -->|No| TYPE{Anonymous/file?}
    TYPE -->|File| DROP[Drop file page]
    TYPE -->|Anonymous| SWAP[Swap/zswap]
    WRITE --> CLEAN[Clean]
    CLEAN --> DROP
    SWAP --> FREE[Free physical page]
    DROP --> FREE
```

## kswapd

```mermaid
flowchart TD
    LOW[Zone below low watermark] --> WAKE[Wake kswapd]
    WAKE --> BALANCE[balance_pgdat]
    BALANCE --> RECLAIM[Reclaim pages]
    RECLAIM --> HIGH{High watermark reached?}
    HIGH -->|No| BALANCE
    HIGH -->|Yes| SLEEP[kswapd sleep]
```
