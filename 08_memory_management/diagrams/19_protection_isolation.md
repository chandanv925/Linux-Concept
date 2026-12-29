# Topic 19 — Protection and Isolation Diagram

## ARM Permission

```mermaid
flowchart TD
    CPU[CPU Access] --> MMU[ARM64 MMU]
    MMU --> PERM{PTE Permission}
    PERM -->|Read/write allowed| ACCESS[Memory Access]
    PERM -->|Execute-never| FAULT[Permission Fault]
    PERM -->|PAN user access| FAULT
    PERM -->|PXN privileged execute| FAULT
    FAULT --> LINUX[Linux fault handler]
```

## Kernel/User Isolation

```mermaid
flowchart TD
    EL0[EL0 User] --> TTBR0[TTBR0 User Tables]
    EL1[EL1 Kernel] --> TTBR1[TTBR1 Kernel Tables]
    TTBR0 --> ASID[ASID]
    TTBR1 --> KERNEL[Kernel mappings]
    ASID --> MMU[ARM64 MMU]
    KERNEL --> MMU
    MMU --> PAN[PAN/PXN/XN]
```

## SMMU Isolation

```mermaid
flowchart TD
    DEV[DMA Device] --> IOVA[Device IOVA]
    IOVA --> SMMU[ARM SMMU]
    SMMU --> DOMAIN{IOMMU Domain}
    DOMAIN -->|Mapped| PA[Physical Address]
    DOMAIN -->|Not mapped| FAULT[DMA Fault]
    PA --> RAM[DRAM]
```
