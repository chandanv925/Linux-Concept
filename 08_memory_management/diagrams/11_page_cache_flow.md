# Topic 11 — Page Cache Flow Diagram

## File-Backed mmap

```mermaid
flowchart TD
    APP[User mmap] --> VMA[File-backed VMA]
    VMA --> TOUCH[First access]
    TOUCH --> FAULT[ARM64 MMU fault]
    FAULT --> LINUX[Linux filemap fault]
    LINUX --> LOOKUP[Page cache lookup]
    LOOKUP --> HIT{Page cache hit?}
    HIT -->|Yes| MAP[Map page cache page]
    HIT -->|No| READ[Read file/storage]
    READ --> CACHE[Insert page cache page]
    CACHE --> MAP
    MAP --> PTE[Install PTE]
    PTE --> RETRY[Retry instruction]
```

## Dirty/Writeback

```mermaid
flowchart TD
    WRITE[User write shared mapping] --> DIRTY[Page marked dirty]
    DIRTY --> WB[Writeback]
    WB --> STORAGE[Filesystem/storage]
    STORAGE --> CLEAN[Page clean]
    MSYNC[msync] --> WB
```

## MAP_SHARED/MAP_PRIVATE

```mermaid
flowchart TD
    MAP[mmap file] --> TYPE{Mapping type}
    TYPE -->|MAP_SHARED| SHARED[Shared page cache page]
    TYPE -->|MAP_PRIVATE| PRIVATE[Private COW page]
    SHARED --> WRITE1[Write updates shared page]
    PRIVATE --> COW[Write causes COW]
    COW --> COPY[Private copy page]
```
