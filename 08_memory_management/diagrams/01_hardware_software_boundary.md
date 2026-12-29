# Topic 01 — Hardware/Software Boundary Diagram

## CPU Access

```mermaid
flowchart TD
    CPU[CPU Instruction] --> VA[Virtual Address]
    VA --> MMU[ARM64 MMU Hardware]
    MMU -->|TLB hit| PA[Physical Address]
    MMU -->|TLB miss| WALK[Translation Table Walk]
    WALK --> PTE[ARM64 PTE/Block Entry]
    PTE --> PA
    PA --> CACHE[Cache Lookup]
    CACHE --> RAM[DRAM Controller / RAM]
```

## Linux Software

```mermaid
flowchart TD
    APP[User Program] --> MMAP[mmap / malloc]
    MMAP --> VMA[Linux VMA Policy]
    VMA --> PT[Linux Page Tables]
    PT --> ARM[ARM64 Translation Entries]
    ARM --> MMU[ARM64 MMU]
    MMU --> RAM[Physical RAM]
```

## DMA and SMMU

```mermaid
flowchart TD
    DEV[DMA Device] --> IOVA[Device DMA Address / IOVA]
    IOVA --> SMMU[ARM SMMU/IOMMU Hardware]
    SMMU --> PA[CPU Physical Address]
    PA --> RAM[DRAM]

    LINUX[Linux DMA API] --> MAP[Create IOVA Mapping]
    MAP --> SMMU
```

## Responsibility Split

```mermaid
flowchart LR
    HW[ARM Hardware] --> H1[Translate virtual addresses]
    HW --> H2[Check permissions]
    HW --> H3[Raise fault]
    HW --> H4[Use TLB/cache]
    HW --> H5[Translate device IOVA through SMMU]

    SW[Linux Software] --> S1[Create virtual address space]
    SW --> S2[Write page tables]
    SW --> S3[Assign VMA policy]
    SW --> S4[Allocate/reclaim pages]
    SW --> S5[Handle page faults]
    SW --> S6[Create DMA mappings]
```
