# Topic 09 — Allocation API Decision Diagram

## API Selection

```mermaid
flowchart TD
    NEED[Allocation Requirement] --> SIZE{Size / context}
    SIZE -->|Small, common object| KMALLOC[kmalloc]
    SIZE -->|Large virtual buffer| VMALLOC[vmalloc]
    SIZE -->|Physical page frames| PAGES[alloc_pages]
    SIZE -->|Flexible large buffer| KVMALLOC[kvmalloc]
    SIZE -->|DMA buffer| DMA[dma_alloc_coherent / dma_map_*]
    SIZE -->|Device register| IO[ioremap]

    KMALLOC --> CONT{Physical continuity required?}
    CONT -->|Yes| DMA
    CONT -->|No| USE1[Use kmalloc]
    VMALLOC --> VIRTUAL[Virtual continuity]
    PAGES --> PHYSICAL[Physical continuity order]
    KVMALLOC --> BEST[Best effort kmalloc/vmalloc]
```

## Physical/Virtual Continuity

```mermaid
flowchart TD
    API[Allocation API] --> VIRTUAL{Virtual continuity?}
    VIRTUAL -->|Yes| VRANGE[One contiguous virtual range]
    VIRTUAL -->|No| SCATTER[Scattered virtual ranges]
    VRANGE --> PHYSICAL{Physical continuity?}
    PHYSICAL -->|Yes| PFN[Contiguous PFNs]
    PHYSICAL -->|No| SCATTERPFN[Scattered PFNs]
    PFN --> KMALLOC[kmalloc / alloc_pages]
    SCATTERPFN --> VMALLOC[vmalloc]
```

## DMA

```mermaid
flowchart TD
    CPU[CPU Memory] --> DMAAPI[Linux DMA API]
    DMAAPI --> IOVA[Device DMA Address / IOVA]
    IOVA --> SMMU[ARM SMMU/IOMMU]
    SMMU --> PA[CPU Physical Address]
    PA --> RAM[DRAM]
```
