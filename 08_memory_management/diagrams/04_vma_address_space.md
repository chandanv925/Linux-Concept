# Topic 04 — Address Space and VMA Diagram

## Process Address Space

```mermaid
flowchart TD
    PROC[Process] --> MM[mm_struct]
    MM --> VMA1[Code VMA]
    MM --> VMA2[Heap VMA]
    MM --> VMA3[mmap VMA]
    MM --> VMA4[Stack VMA]
    MM --> PGD[Process PGD]
    PGD --> PT[ARM64 Page Tables]
    PT --> MMU[ARM64 MMU]
    MMU --> RAM[Physical RAM]
```

## `mmap` Flow

```mermaid
flowchart TD
    APP[User mmap] --> SYSCALL[sys_mmap]
    SYSCALL --> DOMMAP[do_mmap]
    DOMMAP --> VMA[Create/merge VMA]
    VMA --> PGD[No physical page necessarily]
    PGD --> RETURN[Return virtual address]
    RETURN --> TOUCH[First access]
    TOUCH --> FAULT[ARM64 page fault]
    FAULT --> LINUX[Linux page-fault handler]
    LINUX --> PAGE[Allocate/load page]
    PAGE --> PTE[Install PTE]
    PTE --> RETRY[Retry instruction]
```

## VMA Lookup

```mermaid
flowchart TD
    FAULT[Fault address] --> LOOKUP[find_vma / vma_lookup]
    LOOKUP --> FOUND{VMA found?}
    FOUND -->|No| SEGV[SIGSEGV]
    FOUND -->|Yes| PERM{Permission valid?}
    PERM -->|No| SEGV
    PERM -->|Yes| TYPE{Mapping type}
    TYPE --> ANON[Anonymous]
    TYPE --> FILE[File-backed]
    TYPE --> SWAP[Swap]
    TYPE --> STACK[Stack growth]
    ANON --> HANDLE[Fault handler]
    FILE --> HANDLE
    SWAP --> HANDLE
    STACK --> HANDLE
```
