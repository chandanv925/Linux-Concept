# Topic 05 — Page Fault Flow Diagram

## ARM64 to Linux

```mermaid
flowchart TD
    CPU[CPU Instruction/Data Access] --> MMU[ARM64 MMU]
    MMU -->|Translation/permission fault| ESR[ESR Syndrome]
    MMU -->|Fault address| FAR[FAR Address]
    ESR --> ENTRY[ARM64 Exception Entry]
    FAR --> ENTRY
    ENTRY --> MEM[do_mem_abort]
    MEM --> PF[do_page_fault]
    PF --> USER{User or kernel fault?}
    USER -->|User| USERFAULT[__do_user_fault]
    USER -->|Kernel| KFAULT[Kernel fault handling]
    USERFAULT --> HANDLE[handle_mm_fault]
    HANDLE --> GENERIC[__handle_mm_fault]
```

## Linux Fault Policy

```mermaid
flowchart TD
    FAULT[Fault Address] --> VMA[find_vma / vma_lookup]
    VMA --> FOUND{VMA exists?}
    FOUND -->|No| SEGV[SIGSEGV]
    FOUND -->|Yes| PERM{Permission valid?}
    PERM -->|No| SEGV
    PERM -->|Yes| TYPE{Fault type}
    TYPE --> ANON[Anonymous demand page]
    TYPE --> COW[Copy-on-write]
    TYPE --> SWAP[Swap-in]
    TYPE --> FILE[File-backed load]
    TYPE --> STACK[Stack growth]
    TYPE --> NUMA[NUMA migration]
    ANON --> PAGE[Allocate/load page]
    COW --> PAGE
    SWAP --> PAGE
    FILE --> PAGE
    STACK --> PAGE
    NUMA --> PAGE
    PAGE --> PTE[Install PTE]
    PTE --> RETRY[Retry instruction]
```

## Minor Versus Major

```mermaid
flowchart TD
    FAULT[Page Fault] --> IO{Storage I/O required?}
    IO -->|No| MINOR[Minor Fault]
    IO -->|Yes| MAJOR[Major Fault]
    MINOR --> ZERO[Zero/new anonymous page]
    MINOR --> COW[Copy-on-write]
    MINOR --> CACHE[Page cache hit]
    MAJOR --> SWAP[Swap storage]
    MAJOR --> FILE[File storage]
```
