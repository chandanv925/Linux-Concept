# Topic 13 — Swap and zswap Flow Diagram

## Swap-Out

```mermaid
flowchart TD
    ANON[Anonymous Page] --> RECLAIM[Reclaim Candidate]
    RECLAIM --> SLOT[Allocate Swap Slot]
    SLOT --> ZSWAP{zswap enabled and compressible?}
    ZSWAP -->|Yes| COMP[Compress]
    COMP --> POOL[zswap Pool]
    ZSWAP -->|No| STORAGE[Swap Storage / zram]
    POOL --> PTE[Replace PTE with Swap Entry]
    STORAGE --> PTE
    PTE --> FREE[Free Physical Page]
```

## Swap-In

```mermaid
flowchart TD
    ACCESS[CPU Access] --> FAULT[ARM64 Fault]
    FAULT --> SWAPENTRY[Swap Entry]
    SWAPENTRY --> ZHIT{zswap hit?}
    ZHIT -->|Yes| DECOMP[Decompress]
    ZHIT -->|No| READ[Read Swap Storage]
    DECOMP --> PAGE[Allocate Page]
    READ --> PAGE
    PAGE --> PTE[Install PTE]
    PTE --> RETRY[Retry Instruction]
```

## zswap versus zram

```mermaid
flowchart LR
    ANON[Anonymous Page] --> ZSWAP[zswap Front Cache]
    ZSWAP --> POOL[Compressed RAM Pool]
    POOL --> BACK[Backing Swap]

    ANON2[Anonymous Page] --> ZRAM[zram Block Device]
    ZRAM --> COMP[Compressed RAM Disk]
```
