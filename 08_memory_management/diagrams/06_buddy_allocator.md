# Topic 06 — Buddy Allocator Diagram

## Split

```mermaid
flowchart TD
    O3[Order-3 block: 8 pages] --> O2A[Order-2 block: 4 pages]
    O3 --> O2B[Order-2 block: 4 pages]
    O2A --> O1A[Order-1 block: 2 pages]
    O2A --> O1B[Order-1 block: 2 pages]
    O1A --> O0A[Order-0 block: 1 page]
    O1A --> O0B[Order-0 block: 1 page]
    O0A --> ALLOC[Allocate requested page]
    O0B --> FREE[Remain free]
    O1B --> FREE
    O2B --> FREE
```

## Coalesce

```mermaid
flowchart TD
    A[Free order-1 block] --> BUDDY{Adjacent buddy free?}
    B[Free order-1 block] --> BUDDY
    BUDDY -->|Yes| O2[Coalesce to order-2 block]
    BUDDY -->|No| KEEP[Remain order-1 blocks]
```

## Allocation Flow

```mermaid
flowchart TD
    API[alloc_pages] --> ALLOC[__alloc_pages]
    ALLOC --> NODE[Node/zone selection]
    NODE --> FREE[get_page_from_freelist]
    FREE --> RMQUEUE[rmqueue]
    RMQUEUE --> ORDER[free_area[order]]
    ORDER --> SPLIT[Split larger block if needed]
    SPLIT --> PAGE[Return struct page]
    PAGE --> PFN[page_to_pfn]
```
