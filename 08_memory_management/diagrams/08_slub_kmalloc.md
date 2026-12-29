# Topic 08 — SLUB and kmalloc Diagram

## Allocation Layers

```mermaid
flowchart TD
    CALL[kmalloc / kmem_cache_alloc] --> SIZE{Size / cache}
    SIZE -->|kmalloc size class| SLUB[SLUB cache]
    SIZE -->|custom cache| CACHE[kmem_cache]
    SLUB --> CPU{Per-CPU freelist}
    CACHE --> CPU
    CPU -->|Object available| OBJ[Return object]
    CPU -->|Empty| REFILL[Refill from slab]
    REFILL --> BUDDY[Buddy allocator]
    BUDDY --> PAGE[Physical page frames]
    PAGE --> SLAB[Divide page into objects]
    SLAB --> OBJ
```

## Object Lifecycle

```mermaid
flowchart TD
    CREATE[kmem_cache_create] --> CACHE[Object Cache]
    CACHE --> ALLOC[kmem_cache_alloc]
    ALLOC --> USE[Use object]
    USE --> FREE[kmem_cache_free]
    FREE --> CPU[Per-CPU freelist]
    CPU --> REUSE[Reuse object]
    REUSE --> USE
    CACHE --> DESTROY[kmem_cache_destroy]
```

## ARM Cache-Line Effect

```mermaid
flowchart LR
    ARM[ARM64 Cache-Line Size] --> ALIGN[SLAB_HWCACHE_ALIGN]
    ALIGN --> OBJ[Object separation]
    OBJ --> FALSE[Less false sharing]
    ARM --> DMA[DMA alignment]
    DMA --> COHERENT[Cache-coherent DMA policy]
```
