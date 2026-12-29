# Topic 14 — Compaction Flow Diagram

## High-Order Allocation

```mermaid
flowchart TD
    REQUEST[High-Order Allocation] --> FREE{Large free block?}
    FREE -->|Yes| RETURN[Return pages]
    FREE -->|No| COMPACT[try_to_compact_pages]
    COMPACT --> ZONE[compact_zone]
    ZONE --> ISOLATE[isolate_migratepages]
    ISOLATE --> MIGRATE[migrate_pages]
    MIGRATE --> FREEPAGES[isolate_freepages]
    FREEPAGES --> COALESCE[Coalesce free blocks]
    COALESCE --> RETRY[Retry allocation]
    RETRY --> RETURN
    RETRY --> FAIL[Allocation failure]
```

## Page Mobility

```mermaid
flowchart TD
    PAGE[Physical Page] --> TYPE{Mobility}
    TYPE -->|Movable| MIGRATE[Can migrate]
    TYPE -->|Reclaimable| RECLAIM[Can reclaim]
    TYPE -->|Unmovable| KEEP[Cannot migrate]
    MIGRATE --> COMPACT[Compaction]
    RECLAIM --> FREE[Reclaim/free]
    KEEP --> BLOCK[Can block range]
```

## Migration

```mermaid
flowchart TD
    OLD[Old Page] --> DEST[Allocate destination]
    DEST --> COPY[Copy page content]
    COPY --> PT[Update page tables/mappings]
    PT --> NEW[New page]
    NEW --> FREEOLD[Free old page]
```
