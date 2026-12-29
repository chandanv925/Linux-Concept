# Topic 15 — Huge Page and THP Diagram

## Huge Mapping

```mermaid
flowchart TD
    VA[Virtual Range] --> TYPE{Mapping type}
    TYPE -->|4K PTE| PTE[512 x 4K PTE]
    TYPE -->|THP| PMD[PMD Block / 2 MiB]
    TYPE -->|HugeTLB| HUGETLB[Explicit Huge Page]
    TYPE -->|PUD| PUD[PUD Block / 1 GiB]
    PTE --> PA[Physical Pages]
    PMD --> PA
    HUGETLB --> PA
    PUD --> PA
```

## THP Collapse/Split

```mermaid
flowchart TD
    FOURK[512 x 4K Pages] --> COLLAPSE{khugepaged / fault collapse}
    COLLAPSE -->|Success| PMD[2 MiB PMD Mapping]
    COLLAPSE -->|Fail| FOURK
    PMD --> SPLIT{Split required?}
    SPLIT -->|COW/mprotect/swap/device| FOURK
    SPLIT -->|No| PMD
```

## ARM Granule

```mermaid
flowchart LR
    GRANULE{ARM64 Granule} -->|4K| G4[4K page / block sizes]
    GRANULE -->|16K| G16[16K page / block sizes]
    GRANULE -->|64K| G64[64K page / block sizes]
    G4 --> TABLE[Translation table layout]
    G16 --> TABLE
    G64 --> TABLE
    TABLE --> TLB[TLB coverage]
```
