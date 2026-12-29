# Topic 16 — KSM Flow Diagram

## Scan and Merge

```mermaid
flowchart TD
    SCAN[KSM Scan Thread] --> HASH[Compute Hash]
    HASH --> UNSTABLE[Unstable Tree Lookup]
    UNSTABLE --> COMPARE{Identical?}
    COMPARE -->|No| CANDIDATE[Keep candidate]
    COMPARE -->|Yes| STABLE[Stable Tree]
    STABLE --> WRITEPROTECT[Write-protect mappings]
    WRITEPROTECT --> MERGE[Map to same physical page]
    MERGE --> SHARING[Record sharing]
```

## COW Split

```mermaid
flowchart TD
    WRITE[Process writes shared page] --> FAULT[ARM64 write fault]
    FAULT --> COW[Linux COW handler]
    COW --> ALLOC[Allocate private page]
    ALLOC --> COPY[Copy shared content]
    COPY --> PTE[Install private PTE]
    PTE --> RETRY[Retry write]
```

## KSM Policy

```mermaid
flowchart TD
    RANGE[Anonymous Range] --> MERGEABLE{MADV_MERGEABLE?}
    MERGEABLE -->|No| SKIP[Skip]
    MERGEABLE -->|Yes| RUN{KSM run enabled?}
    RUN -->|No| SKIP
    RUN -->|Yes| SCAN[Scan/compare]
    SCAN --> MERGE[Merge identical]
```
