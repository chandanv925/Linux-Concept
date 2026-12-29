# Topic 02 — ARM64 Translation Diagram

## CPU to Physical Address

```mermaid
flowchart TD
    CPU[ARM64 CPU Instruction] --> VA[Virtual Address]
    VA --> SEL{TTBR0 or TTBR1?}
    SEL -->|EL0 user| TTBR0[TTBR0 Table Base]
    SEL -->|Kernel| TTBR1[TTBR1 Table Base]
    TTBR0 --> ASID[ASID]
    ASID --> TLB{TLB Hit?}
    TTBR1 --> TLB
    TLB -->|Hit| PA[Physical Address]
    TLB -->|Miss| WALK[ARM64 Table Walk]
    WALK --> PGD[PGD]
    PGD --> P4D[P4D if 5-level]
    P4D --> PUD[PUD]
    PUD --> PMD[PMD]
    PMD --> PTE[PTE / Block Entry]
    PTE --> PA
    PA --> ATTR[Memory Attribute / Permission Check]
    ATTR --> RAM[DRAM / Device]
```

## Fault

```mermaid
flowchart TD
    MMU[ARM64 MMU] -->|Cannot translate or permission fails| FAULT[ARM64 Fault]
    FAULT --> ESR[ESR Syndrome]
    FAULT --> FAR[FAR Address]
    ESR --> ENTRY[Architecture Exception Entry]
    FAR --> ENTRY
    ENTRY --> HANDLER[do_mem_abort / do_page_fault]
    HANDLER --> USER{User or kernel fault?}
    USER -->|User| GENERIC[Linux Generic MM]
    USER -->|Kernel| KFAULT[Kernel fault handling]
    GENERIC --> POLICY[Demand page / COW / swap / signal]
```

## TLB Invalidation

```mermaid
flowchart TD
    CHANGE[Linux Changes Page Table] --> INVALIDATE[Architecture TLB Invalidate]
    INVALIDATE --> ASID[ASID-specific or all-ASID invalidation]
    ASID --> TLB[ARM64 TLB]
    TLB --> NEXT[Next access uses new translation]
```
