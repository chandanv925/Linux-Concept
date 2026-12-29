# Topic 10 — DMA and IOVA Flow Diagram

## CPU/Device Address Types

```mermaid
flowchart TD
    CPU[CPU Virtual Address] --> MMU[ARM64 MMU]
    MMU --> PA[CPU Physical Address]
    PA --> RAM[DRAM]

    DEV[DMA Device] --> IOVA[DMA Address / IOVA]
    IOVA --> SMMU[ARM SMMU/IOMMU]
    SMMU --> PA

    KERN[Kernel ioremap Virtual] --> MMIO[MMIO Physical Address]
    MMIO --> REG[Device Register]
```

## Coherent DMA

```mermaid
flowchart TD
    DRIVER[Platform Driver] --> DMAALLOC[dma_alloc_coherent]
    DMAALLOC --> CPUADDR[CPU Virtual Address]
    DMAALLOC --> DMAHANDLE[DMA Handle / IOVA]
    DMAHANDLE --> SMMU[ARM SMMU/IOMMU]
    SMMU --> RAM[DRAM]
    CPUADDR --> RAM
```

## Streaming DMA

```mermaid
flowchart TD
    CPUBUF[CPU Buffer] --> MAP[dma_map_single]
    MAP --> DMAADDR[DMA Address / IOVA]
    DMAADDR --> SMMU[ARM SMMU/IOMMU]
    SMMU --> RAM[DRAM]
    CPUBUF --> SYNC1[dma_sync_for_device]
    SYNC1 --> DEVICE[DMA Device]
    DEVICE --> SYNC2[dma_sync_for_cpu]
    SYNC2 --> CPUBUF
    CPUBUF --> UNMAP[dma_unmap_single]
```
