# Topic 03 — Page-Table Walk Diagram

## Linux Helper Walk

```mermaid
flowchart TD
    VA[Virtual Address] --> PGD[pgd_offset]
    PGD --> P4D{5-level?}
    P4D -->|Yes| P4DENTRY[p4d_offset]
    P4D -->|No, folded| PUD[pud_offset]
    P4DENTRY --> PUD
    PUD --> PMD[pmd_offset]
    PMD --> PTE[pte_offset_map]
    PTE --> ENTRY[ARM64 PTE / Block Entry]
```

## ARM64 Hardware Walk

```mermaid
flowchart TD
    VA[Virtual Address] --> TTBR{TTBR0 / TTBR1}
    TTBR --> PGD[PGD Entry]
    PGD --> P4D[P4D Entry if 5-level]
    P4D --> PUD[PUD Entry]
    PUD --> PMD[PMD Entry]
    PMD --> PTE[PTE Entry]
    PTE --> PFN[Physical Page Frame]
    PUD --> BLOCK1[PUD Block Mapping]
    PMD --> BLOCK2[PMD Block Mapping]
    BLOCK1 --> PA[Physical Address]
    BLOCK2 --> PA
    PFN --> PA
```

## Linux/ARM Responsibility

```mermaid
flowchart LR
    SW[Linux Software] --> S1[Choose mapping policy]
    SW --> S2[Allocate page frames]
    SW --> S3[Set VMA permissions]
    SW --> S4[Call architecture helpers]
    SW --> S5[Invalidate TLB]

    HW[ARM Hardware] --> H1[Walk translation tables]
    HW --> H2[Enforce permissions]
    HW --> H3[Apply memory attributes]
    HW --> H4[Use block/contiguous entries]
    HW --> H5[Raise faults]
```
