# Topic 01 — Function and Source References

## User-Space APIs

| API | Purpose |
|---|---|
| `mmap(2)` | Create a virtual mapping |
| `munmap(2)` | Remove a virtual mapping |
| `brk(2)` | Expand or contract the program break |
| `getpagesize(3)` / `sysconf(_SC_PAGESIZE)` | Obtain page size |
| `open(2)` | Open `/proc/self/pagemap` |
| `pread(2)` | Read pagemap entry |
| `/proc/self/maps` | Show process virtual mappings |
| `/proc/self/pagemap` | Show PFN/swap/not-present information |

## Linux Kernel Entry Paths

| Function | Typical source | Role |
|---|---|---|
| `sys_mmap` / `ksys_mmap` | `mm/mmap.c` | System-call entry for mmap |
| `vm_mmap` | `mm/util.c` | Kernel mmap helper |
| `do_mmap` | `mm/mmap.c` | Creates a VMA/mapping |
| `do_brk_flags` | `mm/mmap.c` | Implements brk policy |
| `sys_munmap` | `mm/mmap.c` | Removes mappings |
| `find_vma` | `mm/mmap.c` | Finds VMA for address |
| `vm_area_struct` | `include/linux/mm_types.h` | Describes virtual range |
| `mm_struct` | `include/linux/mm_types.h` | Describes process address space |

## ARM64 Hardware/Architecture References

| Source | Role |
|---|---|
| `arch/arm64/mm/fault.c` | ARM64 fault entry and fault syndrome handling |
| `arch/arm64/mm/mmu.c` | ARM64 MMU setup and mapping |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table helpers |
| `arch/arm64/include/asm/tlbflush.h` | ARM64 TLB invalidation |
| `arch/arm64/include/asm/memory.h` | ARM64 address-space layout |
| `arch/arm64/kernel/head.S` | Early ARM64 kernel mapping setup |

## DMA and I/O References

| API/source | Role |
|---|---|
| `ioremap` | Map device physical address into kernel virtual space |
| `iounmap` | Remove an I/O mapping |
| `devm_ioremap_resource` | Managed device resource mapping |
| `dma_map_single` | Map CPU memory for DMA |
| `dma_alloc_coherent` | Allocate coherent DMA memory |
| `dma_map_sg` | Map scatter/gather DMA pages |
| `dma-mapping.h` | Generic DMA API |
| `drivers/iommu/arm/` | ARM SMMU/IOMMU implementation |

## Hardware Versus Software

| Question | Hardware | Linux software |
|---|---|---|
| Who translates virtual address? | ARM64 MMU | Linux writes page tables |
| Who allocates physical page? | Hardware does not allocate | Linux buddy/SLUB policy |
| Who decides `mmap` policy? | Hardware does not decide | Linux VMA/mmap policy |
| Who creates DMA IOVA? | SMMU hardware translates | Linux DMA API creates mapping |
| Who raises page fault? | ARM64 CPU/MMU | Linux handles fault |
| Who decides OOM victim? | Hardware does not decide | Linux OOM policy |

## Kernel Version Note

Function names and source paths change between kernel releases. Topic 01
uses the kernel version identified in the topic trace. When a function is
renamed or moved, use `git grep` and `cscope`/`ctags` to find the equivalent.

---

# Topic 02 — ARM64 MMU Function and Source References

## ARM64 Architecture Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/fault.c` | ARM64 fault entry and syndrome handling |
| `arch/arm64/mm/mmu.c` | ARM64 MMU setup, mapping, and paging init |
| `arch/arm64/mm/proc.S` | CPU MMU switch and system-register helpers |
| `arch/arm64/kernel/head.S` | Early kernel page-table and MMU setup |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table helpers |
| `arch/arm64/include/asm/tlbflush.h` | ARM64 TLB invalidation helpers |
| `arch/arm64/include/asm/memory.h` | ARM64 address-space layout |
| `arch/arm64/include/asm/pgtable-prot.h` | ARM64 permissions/attributes |

## ARM64 Functions

| Function | Role |
|---|---|
| `do_page_fault` | User/kernel page-fault dispatch |
| `do_mem_abort` | Memory-abort exception entry |
| `do_translation_fault` | Translation fault handling |
| `do_bad_area` | Invalid fault-area handling |
| `__do_user_fault` | User fault signal/reporting |
| `cpu_switch_mm` | Switch user MMU context |
| `__cpu_do_switch_mm` | Architecture MMU switch |
| `__flush_tlb_*` | TLB invalidation helper |
| `__tlbi` | Architecture TLBI operation |
| `paging_init` | Initialize kernel paging |
| `map_mem` | Map physical memory |
| `create_pgd_mapping` | Create page-table mapping |
| `__create_page_tables` | Early page-table creation |
| `__enable_mmu` | Enable ARM64 MMU |

Exact function names vary by kernel release.

## System Registers

| Register | Meaning |
|---|---|
| `TTBR0_EL1` | User translation-table base |
| `TTBR1_EL1` | Kernel translation-table base |
| `TCR_EL1` | Translation control |
| `MAIR_EL1` | Memory attributes |
| `SCTLR_EL1` | System control |
| `ESR_EL1` | Exception syndrome |
| `FAR_EL1` | Fault address |
| `CONTEXTIDR_EL1` | Context/ASID-related state |

Normal user space cannot read EL1 system registers.

## Hardware Versus Software

| Item | Hardware | Linux software |
|---|---|---|
| TTBR0/TTBR1 | MMU uses base registers | Linux configures them |
| ASID | MMU uses ASID | Linux allocates/reuses |
| TLB | Hardware caches translations | Linux invalidates |
| Table walk | ARM64 MMU performs | Linux writes entries |
| Fault | ARM64 CPU/MMU raises | Linux handles policy |
| Granule | Hardware supports selected granule | Kernel configuration selects |
| 4/5-level | Hardware supports configured mode | Kernel configuration selects |
| Permission | MMU enforces | Linux sets PTE bits |

---

# Topic 03 — Page-Table Function and Source References

## Generic Linux Page-Table Sources

| Source | Role |
|---|---|
| `include/linux/pgtable.h` | Generic page-table API |
| `include/linux/mm.h` | Memory-management interfaces |
| `include/linux/mm_types.h` | `mm_struct`, VMA, page metadata |
| `mm/memory.c` | Generic page fault/mapping operations |
| `mm/mmap.c` | VMA/mapping operations |
| `mm/page_vma_mapped.c` | Page/VMA mapping traversal |

## Generic Linux Helpers

| Helper | Role |
|---|---|
| `pgd_offset` | Find PGD entry |
| `p4d_offset` | Find P4D entry |
| `pud_offset` | Find PUD entry |
| `pmd_offset` | Find PMD entry |
| `pte_offset_map` | Find/map PTE |
| `pte_present` | Test present/valid |
| `pte_dirty` | Test dirty |
| `pte_accessed` | Test access flag |
| `set_pte` | Write PTE |
| `ptep_get` | Read PTE |
| `ptep_set_access_flags` | Update access/dirty flags |
| `ptep_set_wrprotect` | Set write-protected PTE |
| `pmd_trans_huge` | Detect transparent huge PMD |

## ARM64 Sources

| Source | Role |
|---|---|
| `arch/arm64/include/asm/pgtable.h` | ARM64 PTE/PMD/PUD helpers |
| `arch/arm64/include/asm/pgtable-types.h` | ARM64 page-table types |
| `arch/arm64/include/asm/pgtable-prot.h` | ARM64 permissions/attributes |
| `arch/arm64/mm/mmu.c` | ARM64 mapping creation |
| `arch/arm64/mm/fault.c` | ARM64 fault handling |
| `arch/arm64/mm/trans_pgd.c` | Temporary translation tables |

## ARM64 PTE Fields

| Field | Meaning |
|---|---|
| Valid | Entry valid |
| AF | Access flag |
| AP | Access permission |
| SH | Shareability |
| AttrIdx | Memory attribute index |
| UXN | User execute-never |
| PXN | Privileged execute-never |
| Contiguous | Contiguous-entry hint |
| Output address | Physical page frame |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Table walk | Performs | Linux writes entries |
| PTE valid | Enforces | Linux sets/clears |
| PTE permissions | Enforces | Linux sets AP |
| Memory attributes | Applies | Linux sets AttrIdx |
| Block entry | Uses | Linux decides |
| Contiguous PTE | Uses | Linux decides |
| Access flag | Hardware sets/uses | Linux reads/clears |
| PFN | Hardware output address | Linux allocates page |

---

# Topic 04 — Address-Space and VMA Function References

## Linux Kernel Sources

| Source | Role |
|---|---|
| `include/linux/mm_types.h` | `mm_struct`, `vm_area_struct` |
| `include/linux/mm.h` | VMA/mapping interfaces |
| `mm/mmap.c` | mmap/brk/VMA operations |
| `mm/memory.c` | Fault/mapping operations |
| `mm/util.c` | Kernel mmap helpers |
| `mm/vma.c` | VMA merge/split/map operations |
| `mm/vma.h` | Internal VMA helpers |

## Linux Functions

| Function | Role |
|---|---|
| `sys_mmap` / `ksys_mmap` | mmap system-call entry |
| `sys_munmap` | munmap system-call entry |
| `do_mmap` | Create mapping/VMA |
| `vm_mmap` | Kernel mmap helper |
| `do_brk_flags` | brk policy |
| `find_vma` | Find VMA for address |
| `vma_lookup` | VMA lookup |
| `vma_merge` | Merge compatible VMA |
| `vma_expand` | Expand VMA |
| `vma_shrink` | Shrink VMA |
| `vm_area_alloc` | Allocate VMA object |
| `vm_area_add_anon_vma` | Add anonymous VMA metadata |
| `vm_area_free` | Free VMA object |

## ARM64 Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/mmu.c` | ARM64 mapping setup |
| `arch/arm64/mm/fault.c` | ARM64 fault entry |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table helpers |
| `arch/arm64/include/asm/tlbflush.h` | TLB invalidation |
| `arch/arm64/include/asm/memory.h` | Address-space layout |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| User address space | TTBR0/MMU | Linux `mm_struct`/VMAs |
| ASID | MMU context | Linux assigns/reuses |
| VMA | Hardware does not know | Linux policy |
| `mmap` | Hardware does not decide | Linux creates VMA |
| `brk` | Hardware does not decide | Linux changes heap |
| Fault | MMU reports | Linux VMA lookup |
| Permission | MMU enforces | Linux VMA/PTE policy |
| Stack growth | Hardware raises fault | Linux VMA growth policy |

---

# Topic 05 — Page-Fault Function and Source References

## ARM64 Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/fault.c` | ARM64 fault entry and handling |
| `arch/arm64/mm/mmu.c` | ARM64 MMU setup/mapping |
| `arch/arm64/kernel/entry.S` | Exception entry |
| `arch/arm64/include/asm/esr.h` | ESR syndrome definitions |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table helpers |

## ARM64 Functions

| Function | Role |
|---|---|
| `do_mem_abort` | Memory-abort exception entry |
| `do_page_fault` | Page-fault dispatch |
| `do_translation_fault` | Translation fault |
| `do_bad_area` | Invalid fault area |
| `__do_user_fault` | User fault signal/report |

## Generic Linux Functions

| Function | Role |
|---|---|
| `handle_mm_fault` | Main generic MM fault handler |
| `__handle_mm_fault` | Walk page tables/select fault |
| `do_fault` | File-backed fault |
| `do_anonymous_page` | Anonymous demand page |
| `do_cow_fault` | Copy-on-write fault |
| `do_wp_page` | Write-protection fault |
| `do_swap_page` | Swap-in fault |
| `do_numa_page` | NUMA migration fault |
| `do_fault_oop` | Fault handler error |
| `vmf_insert_pfn` | Insert PFN mapping |
| `page_add_new_anon_rmap` | Add anonymous rmap |

## Generic Linux Sources

| Source | Role |
|---|---|
| `mm/memory.c` | Page fault/mapping operations |
| `mm/mmap.c` | VMA/mapping operations |
| `mm/filemap.c` | File-backed page cache |
| `mm/swap_state.c` | Swap cache |
| `mm/oom_kill.c` | OOM handling |

## Hardware Versus Software

| Event | ARM hardware | Linux software |
|---|---|---|
| Fault | Raises | Handles policy |
| ESR | Reports syndrome | Decodes |
| FAR | Reports address | Uses for VMA lookup |
| Demand page | Hardware raises fault | Linux allocates page |
| COW | Hardware raises permission fault | Linux copies page |
| Swap-in | Hardware raises fault | Linux reads swap |
| File fault | Hardware raises fault | Linux loads page cache/file |
| Invalid access | Hardware raises fault | Linux sends SIGSEGV |

---

# Topic 06 — Buddy Allocator Function and Source References

## Linux Sources

| Source | Role |
|---|---|
| `mm/page_alloc.c` | Buddy allocator/page allocation |
| `mm/page_isolation.c` | Page migration isolation |
| `mm/compaction.c` | Compaction |
| `include/linux/gfp.h` | GFP flags |
| `include/linux/mm.h` | Page allocation interfaces |
| `include/linux/mm_types.h` | `struct page` |
| `include/linux/page-flags.h` | Page flags |

## Linux Functions

| Function | Role |
|---|---|
| `alloc_pages` | Allocate physical pages |
| `__alloc_pages` | Main allocation entry |
| `__alloc_pages_nodemask` | Allocation with node mask |
| `get_page_from_freelist` | Select zone/free list |
| `rmqueue` | Remove page block |
| `__rmqueue` | Remove block by order |
| `__rmqueue_smallest` | Remove smallest buddy block |
| `free_pages` | Free physical pages |
| `__free_pages` | Free page block |
| `__free_one_page` | Coalesce/free one block |
| `page_to_pfn` | Page to PFN |
| `pfn_to_page` | PFN to page |
| `get_order` | Calculate order |

## Procfs

| Interface | Role |
|---|---|
| `/proc/buddyinfo` | Free buddy blocks by node/zone/order |
| `/proc/pagetypeinfo` | Page types/migration ranges |
| `/proc/zoneinfo` | Zone free/watermark state |
| `/proc/vmstat` | Allocation/reclaim counters |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Physical page frame | RAM block | Linux `struct page`/PFN |
| Contiguous pages | DMA/MMU uses | Buddy allocator allocates |
| DMA address | Device/SMMU uses | Linux DMA API |
| Free page selection | Hardware does not choose | Buddy allocator |
| Split/coalesce | Hardware does not perform | Buddy allocator |
| Fragmentation | Hardware sees physical layout | Linux policy |
| Page granule | ARM supports | Kernel config chooses |

---

# Topic 07 — Zones and NUMA Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/page_alloc.c` | Zone/node allocation |
| `mm/mempolicy.c` | NUMA memory policy |
| `mm/migrate.c` | Page migration |
| `include/linux/mmzone.h` | Zone/node structures |
| `include/linux/mm_types.h` | Page/node metadata |
| `include/linux/nodemask.h` | Node masks |
| `include/linux/mempolicy.h` | Memory-policy interfaces |

## Linux Functions

| Function | Role |
|---|---|
| `alloc_pages_node` | Allocate on node |
| `__alloc_pages_nodemask` | Allocation with node mask |
| `get_page_from_freelist` | Select zone/free list |
| `node_zonelist` | Create node zonelist |
| `zonelist` | Zone fallback order |
| `numa_mem_id` | Current NUMA memory node |
| `cpuset_mems_allowed` | Allowed memory nodes |
| `set_mempolicy` | Set process policy |
| `get_mempolicy` | Read process policy |
| `mbind` | Bind VMA range |
| `migrate_pages` | Move pages |
| `move_pages` | Move pages/status |

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/zoneinfo` | Zone free/watermark state |
| `/proc/self/numa_maps` | Process NUMA mappings |
| `/sys/devices/system/node/node*/cpumap` | CPU set |
| `/sys/devices/system/node/node*/distance` | Node distance |
| `/sys/devices/system/node/node*/meminfo` | Node memory |
| `/sys/devices/system/node` | Node topology |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| DRAM range | Memory controller/interconnect | Linux zone/node |
| DMA address width | Device/SMMU | Linux DMA API/GFP |
| NUMA latency | Interconnect | Linux distance/policy |
| CPU-to-node | Hardware topology | Linux sysfs/node maps |
| Zone fallback | Hardware does not decide | Linux zonelist |
| Memory policy | Hardware does not decide | Linux bind/preferred/interleave |
| Zone watermark | Hardware does not decide | Linux reclaim policy |

---

# Topic 08 — SLUB and kmalloc Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/slub.c` | SLUB allocator |
| `mm/slab.c` | SLAB allocator |
| `mm/slob.c` | SLOB allocator |
| `include/linux/slab.h` | kmalloc/kmem_cache interfaces |
| `include/linux/gfp.h` | GFP flags |
| `include/linux/mm.h` | Page allocation interfaces |

## Linux Functions

| Function | Role |
|---|---|
| `kmalloc` | Allocate kernel buffer |
| `kfree` | Free kernel buffer |
| `__kmalloc` | Internal kmalloc |
| `kmem_cache_create` | Create object cache |
| `kmem_cache_destroy` | Destroy object cache |
| `kmem_cache_alloc` | Allocate object |
| `kmem_cache_free` | Free object |
| `slab_alloc` | SLAB allocation |
| `slab_free` | SLAB free |
| `alloc_slab_page` | Allocate slab page |
| `get_slab_page` | Get slab page |
| `new_slab` | Create slab |

Exact functions vary by allocator/kernel release.

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/slabinfo` | Slab cache statistics |
| `/sys/kernel/slab` | SLUB cache sysfs |
| `/proc/vmstat` | Allocation counters |
| `/proc/meminfo` | Slab memory |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Cache line | ARM cache hardware | SLAB_HWCACHE_ALIGN |
| Alignment | CPU/DMA requirements | kmem_cache flags |
| Object cache | Hardware does not create | Linux kmem_cache |
| Size class | Hardware does not decide | kmalloc size classes |
| Per-CPU freelist | CPU hardware executes | SLUB software |
| Page supply | Hardware supplies RAM | Buddy allocator |
| DMA address | Device/SMMU | DMA API |

---

# Topic 09 — Allocation API Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/slub.c` | SLUB/kmalloc |
| `mm/page_alloc.c` | Buddy allocation |
| `mm/vmalloc.c` | vmalloc |
| `mm/util.c` | kvmalloc/kvfree |
| `include/linux/slab.h` | kmalloc/kfree |
| `include/linux/vmalloc.h` | vmalloc/vfree |
| `include/linux/mm.h` | alloc_pages/page APIs |
| `include/linux/gfp.h` | GFP flags |
| `include/linux/dma-mapping.h` | DMA API |

## Linux Functions

| Function | Role |
|---|---|
| `kmalloc` | Small kernel allocation |
| `kfree` | Free kmalloc |
| `vmalloc` | Virtual-contiguous allocation |
| `vfree` | Free vmalloc |
| `alloc_pages` | Allocate physical page frames |
| `free_pages` | Free page frames |
| `__free_pages` | Free page block |
| `kvmalloc` | Best-effort kmalloc/vmalloc |
| `kvfree` | Free kvmalloc |
| `__get_free_pages` | Low-level physical allocation |
| `virt_to_phys` | Kernel virtual to physical |
| `vmalloc_to_page` | vmalloc address to page |
| `page_to_pfn` | Page to PFN |
| `dma_alloc_coherent` | Coherent DMA allocation |
| `dma_map_single` | Streaming DMA map |
| `dma_map_sg` | Scatter/gather DMA map |

## Hardware Versus Software

| Requirement | ARM hardware | Linux software |
|---|---|---|
| Virtual continuity | MMU creates | vmalloc/kvmalloc |
| Physical continuity | CPU/DMA uses PFNs | alloc_pages/buddy |
| DMA address | Device/SMMU | DMA API |
| Cache coherency | Cache hardware | DMA API/driver |
| Address width | DMA engine | GFP/DMA API |
| Atomic allocation | Hardware no sleep | GFP_ATOMIC |
| Sleepable allocation | Hardware no sleep | GFP_KERNEL |

---

# Topic 10 — ioremap and DMA Function References

## Linux Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/ioremap.c` | ARM64 I/O mapping |
| `drivers/iommu/arm/` | ARM SMMU/IOMMU |
| `drivers/iommu/` | IOMMU core |
| `include/linux/io.h` | I/O mapping interfaces |
| `include/linux/dma-mapping.h` | DMA API |
| `include/linux/dma-direct.h` | Direct DMA |
| `include/linux/dma-map-ops.h` | DMA ops |
| `kernel/dma/` | DMA core |

## Linux Functions

| Function | Role |
|---|---|
| `ioremap` | Map device physical address |
| `iounmap` | Remove I/O mapping |
| `devm_ioremap_resource` | Managed resource mapping |
| `ioremap_wc` | Write-combined I/O mapping |
| `dma_alloc_coherent` | Coherent DMA allocation |
| `dma_free_coherent` | Free coherent DMA |
| `dma_map_single` | Streaming DMA map |
| `dma_unmap_single` | Streaming DMA unmap |
| `dma_map_sg` | Scatter/gather map |
| `dma_unmap_sg` | Scatter/gather unmap |
| `dma_sync_single_for_device` | CPU to device sync |
| `dma_sync_single_for_cpu` | Device to CPU sync |
| `dma_mapping_error` | Check DMA mapping error |
| `dma_alloc_noncoherent` | Non-coherent DMA allocation |

## ARM Hardware/Software

| Item | ARM hardware | Linux software |
|---|---|---|
| MMIO | Device memory attributes | ioremap |
| DMA address | Device/SMMU | DMA API |
| IOVA | SMMU input | IOMMU domain mapping |
| Cache coherency | Cache hardware | DMA API/driver |
| Bounce buffer | Hardware cannot solve | Linux policy |
| Device isolation | SMMU hardware | IOMMU domain |

---

# Topic 11 — Page Cache Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/filemap.c` | Page cache/file mapping |
| `mm/memory.c` | File-backed fault/mapping |
| `mm/readahead.c` | Readahead |
| `mm/page-writeback.c` | Writeback |
| `fs/` | Filesystem integration |
| `include/linux/fs.h` | File/page-cache interfaces |
| `include/linux/pagemap.h` | Page-cache helpers |
| `include/linux/mm.h` | Mapping interfaces |

## Linux Functions

| Function | Role |
|---|---|
| `filemap_fault` | File-backed page fault |
| `filemap_map_pages` | Map multiple file pages |
| `filemap_get_page` | Get page cache page |
| `find_get_page` | Find page cache page |
| `folio_lock` | Lock folio |
| `folio_wait_stable` | Wait stable folio |
| `page_cache_ra_unbounded` | Readahead |
| `do_sync_mapping_range` | Sync mapping range |
| `generic_file_read_iter` | Generic file read |
| `generic_file_write_iter` | Generic file write |
| `filemap_write_and_wait_range` | Writeback/wait |
| `mark_page_dirty` | Mark dirty |
| `folio_mark_dirty` | Mark folio dirty |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Page cache | Hardware does not know | Linux page cache |
| File fault | MMU raises | Linux filemap fault |
| Readahead | Hardware does not decide | Linux policy |
| Dirty/writeback | Hardware does not decide | Linux page flags |
| MAP_SHARED | Hardware does not know | Linux shared mapping |
| MAP_PRIVATE COW | MMU raises | Linux COW policy |
| DAX | Hardware MMU | Linux filesystem/DAX |
| ARM cache | Cache hardware | Linux cache maintenance |

---

# Topic 12 — Reclaim and LRU Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/vmscan.c` | Reclaim/LRU |
| `mm/page-writeback.c` | Writeback |
| `mm/memcontrol.c` | Cgroup reclaim |
| `mm/swap.c` | Swap interaction |
| `mm/workingset.c` | Refault/workingset |
| `include/linux/mm.h` | Reclaim interfaces |
| `include/linux/page-flags.h` | Page flags |

## Linux Functions

| Function | Role |
|---|---|
| `kswapd` | Background reclaim thread |
| `balance_pgdat` | Balance node reclaim |
| `shrink_node` | Reclaim node |
| `shrink_lruvec` | Reclaim LRU vector |
| `shrink_folio_list` | Reclaim folio list |
| `reclaim_pages` | Reclaim pages |
| `folio_referenced` | Reference check |
| `folio_mkclean` | Clean page |
| `pageout` | Writeback page |
| `wakeup_kswapd` | Wake reclaim |
| `workingset_refault` | Refault accounting |
| `mem_cgroup_reclaim` | Cgroup reclaim |

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/meminfo` | Memory counters |
| `/proc/vmstat` | Reclaim/writeback counters |
| `/proc/zoneinfo` | Zone watermarks |
| `/proc/self/smaps_rollup` | Process RSS/PSS |
| `/proc/<pid>/smaps` | Detailed mapping |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Memory pressure | Hardware supplies RAM | Linux reclaim |
| Reclaim candidate | Hardware does not choose | Linux LRU |
| Active/inactive | Hardware does not know | Linux LRU |
| Refault | Hardware raises access | Linux accounting |
| Dirty page | Cache hardware state | Linux dirty/writeback |
| kswapd | Hardware does not run | Linux thread |
| Cgroup limit | Hardware does not know | Linux cgroup reclaim |

---

# Topic 13 — Swap and zswap Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/memory.c` | Swap-in fault |
| `mm/swap_state.c` | Swap cache |
| `mm/swapfile.c` | Swap table/files |
| `mm/zswap.c` | zswap |
| `mm/page_io.c` | Swap I/O |
| `drivers/block/zram/zram_drv.c` | zram |
| `include/linux/swap.h` | Swap interfaces |
| `include/linux/zswap.h` | zswap interfaces |

## Linux Functions

| Function | Role |
|---|---|
| `do_swap_page` | Swap-in fault |
| `swapin_readahead` | Swap readahead |
| `add_to_swap` | Add swap slot |
| `get_swap_page` | Allocate swap slot |
| `put_swap_page` | Release swap slot |
| `swap_writepage` | Write swap page |
| `__page_file_index` | Page/file index |
| `zswap_store` | Store compressed page |
| `zswap_load` | Load compressed page |
| `zswap_writeback_entry` | Evict to backing swap |
| `shrink_page_list` | Reclaim/swap page |

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/swaps` | Active swap |
| `/proc/meminfo` | Swap/free counters |
| `/proc/vmstat` | Swap I/O counters |
| `/proc/self/status` | Process VmSwap |
| `/sys/module/zswap/parameters/*` | zswap configuration |
| `/sys/kernel/debug/zswap` | zswap debug stats |
| `/proc/sys/vm/swappiness` | Swappiness |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Swap entry fault | MMU raises | Linux swap-in |
| Swap storage | Storage controller | Linux swap I/O |
| zswap compression | CPU executes | Linux zswap |
| zram | CPU/block | Linux zram |
| Swappiness | Hardware does not decide | Linux policy |
| Swap slot | Hardware does not allocate | Linux swap table |
| Swap cache | Hardware does not know | Linux swap cache |

---

# Topic 14 — Compaction Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/compaction.c` | Compaction |
| `mm/migrate.c` | Page migration |
| `mm/page_alloc.c` | Buddy/high-order allocation |
| `mm/page_isolation.c` | Page isolation |
| `include/linux/migrate.h` | Migration interfaces |
| `include/linux/pageblock-flags.h` | Pageblock flags |

## Linux Functions

| Function | Role |
|---|---|
| `compact_zone` | Compact zone |
| `compact_zone_order` | Compact for order |
| `try_to_compact_pages` | Try compaction |
| `isolate_migratepages` | Isolate migratable pages |
| `isolate_freepages` | Isolate free pages |
| `migrate_pages` | Migrate page list |
| `move_to_new_page` | Move page |
| `__rmqueue` | Buddy allocation |
| `get_page_from_freelist` | Zone/free selection |
| `alloc_contig_range` | Allocate contiguous range |

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/buddyinfo` | Free buddy blocks |
| `/proc/pagetypeinfo` | Page migration types |
| `/proc/vmstat` | Compaction counters |
| `/proc/zoneinfo` | Zone free state |
| `/sys/kernel/mm/compaction` | Compaction controls |
| `/proc/sys/vm/compact_memory` | Manual compact trigger |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Physical layout | RAM/interconnect | Buddy allocator |
| Fragmentation | Hardware sees layout | Linux policy |
| Migration | MMU translates | Linux migrates |
| Contiguous DMA | DMA/SMMU | Linux allocation/DMA API |
| Pageblock | Hardware does not know | Linux classification |
| Compaction | Hardware does not compact | Linux migration |
| High-order allocation | Hardware uses PFNs | Linux buddy |

---

# Topic 15 — Huge Page and THP Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/hugetlb.c` | HugeTLB |
| `mm/huge_memory.c` | THP |
| `mm/memory.c` | Huge-page fault |
| `mm/mprotect.c` | Mapping permission/split |
| `include/linux/hugetlb.h` | HugeTLB interfaces |
| `include/linux/huge_mm.h` | THP interfaces |
| `arch/arm64/mm/mmu.c` | ARM64 block mapping |
| `arch/arm64/include/asm/pgtable.h` | ARM64 PTE/PMD/PUD |

## Linux Functions

| Function | Role |
|---|---|
| `hugetlb_fault` | HugeTLB fault |
| `hugetlb_no_page` | Allocate HugeTLB page |
| `alloc_huge_page` | Allocate huge page |
| `collapse_huge_page` | Collapse THP |
| `split_huge_page` | Split THP |
| `do_huge_pmd_anonymous_page` | Anonymous THP fault |
| `do_huge_pmd_wp_page` | THP COW |
| `pmd_trans_huge` | Detect THP PMD |
| `pmd_devmap` | Device mapping |
| `khugepaged` | THP collapse thread |

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/meminfo` | HugePages fields |
| `/sys/kernel/mm/transparent_hugepage/enabled` | THP policy |
| `/sys/kernel/mm/transparent_hugepage/defrag` | Defrag policy |
| `/sys/kernel/mm/transparent_hugepage/shmem_enabled` | Shmem THP |
| `/sys/kernel/mm/hugepages` | HugeTLB pool |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Huge page | MMU block mapping | Linux allocation/policy |
| THP | Hardware block mapping | Linux collapse/split |
| Contiguous PTE | Hardware uses | Linux creates |
| 4K/16K/64K | Hardware selected granule | Kernel config |
| HugeTLB | Hardware translates | Linux pool/reservation |
| TLB | Hardware caches | Linux invalidates |
| Khugepaged | Hardware does not run | Linux thread |

---

# Topic 16 — KSM Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/ksm.c` | KSM scan/merge |
| `mm/memory.c` | COW fault |
| `include/linux/ksm.h` | KSM interfaces |
| `include/linux/rmap.h` | Reverse mapping |
| `include/linux/mm.h` | Memory interfaces |

## Linux Functions

| Function | Role |
|---|---|
| `ksm_scan_thread` | KSM scan thread |
| `ksm_do_scan` | Scan pages |
| `cmp_and_merge_page` | Compare/merge |
| `try_to_merge_one_page` | Merge one page |
| `ksm_madvise` | MADV_MERGEABLE policy |
| `ksm_might_need_to_copy` | COW copy decision |
| `do_wp_page` | COW write fault |
| `page_add_anon_rmap` | Anonymous reverse map |

## Sysfs

| Interface | Role |
|---|---|
| `/sys/kernel/mm/ksm/run` | Enable/disable |
| `/sys/kernel/mm/ksm/sleep_millisecs` | Scan sleep |
| `/sys/kernel/mm/ksm/pages_to_scan` | Scan batch |
| `/sys/kernel/mm/ksm/pages_shared` | Shared pages |
| `/sys/kernel/mm/ksm/pages_sharing` | Sharing pages |
| `/sys/kernel/mm/ksm/pages_unshared` | Unshared |
| `/sys/kernel/mm/ksm/pages_volatile` | Volatile |
| `/sys/kernel/mm/ksm/full_scans` | Full scans |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Page scan | Hardware does not scan | Linux KSM |
| Hash/compare | CPU executes | Linux KSM |
| Merge | Hardware does not merge | Linux KSM |
| COW fault | ARM MMU raises | Linux COW |
| PTE write-protect | MMU enforces | Linux sets |
| TLB | Hardware caches | Linux invalidates |
| ASID | MMU uses | Linux context |

---

# Topic 17 — Memory Cgroup Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/memcontrol.c` | Memory cgroup |
| `mm/vmscan.c` | Cgroup reclaim |
| `mm/page_alloc.c` | Charge allocation |
| `mm/memory.c` | Page charge |
| `include/linux/memcontrol.h` | Cgroup interfaces |
| `include/linux/cgroup.h` | Cgroup core |

## Linux Functions

| Function | Role |
|---|---|
| `mem_cgroup_charge` | Charge page |
| `mem_cgroup_uncharge` | Uncharge page |
| `mem_cgroup_try_charge` | Try charge |
| `mem_cgroup_calculate_protection` | Protection |
| `mem_cgroup_reclaim` | Cgroup reclaim |
| `mem_cgroup_oom` | Cgroup OOM |
| `mem_cgroup_from_task` | Find task cgroup |
| `mem_cgroup_update_lru_size` | LRU accounting |

## Cgroup v2 Files

| File | Role |
|---|---|
| `memory.current` | Current use |
| `memory.max` | Hard limit |
| `memory.high` | Throttle limit |
| `memory.min` | Hard protection |
| `memory.low` | Best-effort protection |
| `memory.swap.current` | Swap use |
| `memory.swap.max` | Swap limit |
| `memory.events` | Limit/OOM events |
| `memory.stat` | Detailed counters |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| RAM | Memory controller | Cgroup charge |
| Page ownership | MMU maps PFN | Linux cgroup |
| Limit | Hardware does not know | Cgroup max/high |
| Reclaim | Hardware does not decide | Cgroup reclaim |
| OOM | Hardware does not choose | Cgroup OOM |
| Swap | Storage controller | Cgroup swap |
| NUMA | Hardware topology | Cgroup/NUMA |

---

# Topic 18 — OOM Function References

## Linux Sources

| Source | Role |
|---|---|
| `mm/oom_kill.c` | OOM victim selection |
| `mm/memcontrol.c` | Cgroup OOM |
| `mm/page_alloc.c` | Allocation failure |
| `include/linux/oom.h` | OOM interfaces |
| `include/linux/mm.h` | Memory interfaces |
| `kernel/sysctl.c` | OOM sysctl |

## Linux Functions

| Function | Role |
|---|---|
| `out_of_memory` | OOM entry |
| `select_bad_process` | Select victim |
| `oom_badness` | Badness score |
| `oom_kill_process` | Kill victim |
| `mark_oom_victim` | Mark victim |
| `mem_cgroup_oom` | Cgroup OOM |
| `oom_kill_allocating_task` | Allocate-task policy |
| `oom_reaper` | Reap killed process |

## Proc/Sysctl

| Interface | Role |
|---|---|
| `/proc/<pid>/oom_score` | Badness |
| `/proc/<pid>/oom_score_adj` | Adjustment |
| `/proc/sys/vm/overcommit_memory` | Overcommit policy |
| `/proc/sys/vm/overcommit_ratio` | Strict ratio |
| `/proc/sys/vm/panic_on_oom` | Panic policy |
| `/proc/sys/vm/oom_kill_allocating_task` | Allocating task policy |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Memory exhaustion | RAM/controller | Linux OOM |
| Badness | Hardware does not compute | Linux oom_badness |
| Victim | Hardware does not choose | Linux select_bad_process |
| SIGKILL | Hardware does not send | Linux oom_kill_process |
| Panic | Hardware does not decide | Linux panic_on_oom |
| Overcommit | Hardware does not decide | Linux policy |
| Cgroup OOM | Hardware does not know | Linux cgroup OOM |

---

# Topic 19 — Protection and Isolation Function References

## ARM64 Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/mmu.c` | ARM64 MMU/mapping |
| `arch/arm64/mm/fault.c` | ARM64 fault |
| `arch/arm64/include/asm/pgtable-prot.h` | Permissions/attributes |
| `arch/arm64/include/asm/pgtable.h` | PTE helpers |
| `arch/arm64/kernel/cpufeature.c` | CPU feature detection |
| `arch/arm64/kernel/entry.S` | Exception entry |

## Linux Sources

| Source | Role |
|---|---|
| `mm/kasan/` | KASAN |
| `mm/kfence.c` | KFENCE |
| `mm/kmsan/` | KMSAN |
| `security/` | Security policy |
| `drivers/iommu/` | IOMMU/SMMU |
| `kernel/kexec_core.c` | KASLR/relocation |
| `arch/arm64/mm/kasan_init.c` | ARM64 KASAN |

## Linux Functions

| Function | Role |
|---|---|
| `set_memory_ro` | Read-only mapping |
| `set_memory_rw` | Read/write mapping |
| `set_memory_nx` | Execute-never |
| `set_memory_x` | Executable |
| `copy_from_user` | User access |
| `copy_to_user` | User access |
| `kasan_report` | KASAN report |
| `kfence_alloc` | KFENCE allocation |
| `kmsan_unpoison` | KMSAN unpoison |
| `iommu_map` | IOMMU map |
| `iommu_unmap` | IOMMU unmap |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| XN/PXN | MMU enforces | Linux sets PTE |
| PAN | Hardware prevents | Linux uaccess |
| KASLR | Hardware translates | Linux randomizes |
| KPTI | Hardware uses tables | Linux separates |
| KASAN | Hardware raises fault | Linux shadow |
| KFENCE | MMU guard fault | Linux sampling |
| KMSAN | Hardware executes | Linux shadow |
| SMMU isolation | SMMU hardware | Linux IOMMU domain |

---

# Topic 20 — Debugging and Profiling References

## Kernel Sources

| Source | Role |
|---|---|
| `mm/` | Memory management |
| `mm/kasan/` | KASAN |
| `mm/kfence.c` | KFENCE |
| `mm/kmsan/` | KMSAN |
| `mm/page_owner.c` | Page-owner |
| `mm/slub.c` | SLUB debug |
| `kernel/trace/` | Ftrace |
| `kernel/bpf/` | BPF |
| `tools/perf/` | Perf |
| `tools/testing/selftests/` | Selftests |

## Tracepoints

| Event | Role |
|---|---|
| `page_fault` | Fault |
| `kmem_alloc` | Allocation |
| `kmem_free` | Free |
| `mm_page_alloc` | Page alloc |
| `mm_page_free` | Page free |
| `vmscan:*` | Reclaim |
| `compaction:*` | Compaction |
| `migration:*` | Migration |
| `swap:*` | Swap |

Exact event names vary by kernel release.

## Proc/Sysfs

| Interface | Role |
|---|---|
| `/proc/meminfo` | Global memory |
| `/proc/vmstat` | VM counters |
| `/proc/zoneinfo` | Zones |
| `/proc/buddyinfo` | Buddy |
| `/proc/pagetypeinfo` | Page types |
| `/proc/self/smaps` | Detailed mappings |
| `/proc/self/pagemap` | PFN |
| `/proc/self/numa_maps` | NUMA |
| `/proc/<pid>/status` | RSS/Swap |
| `/proc/<pid>/oom_score` | OOM |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Cache misses | Cache hardware | Perf/BPF |
| NUMA remote | Interconnect | perf/numa tools |
| TLB misses | TLB hardware | perf/ftrace |
| DMA/SMMU | DMA/SMMU | BPF/ftrace |
| Page granule | Hardware selected | proc/sysfs |
| Memory bugs | Hardware fault | KASAN/KFENCE |
| Leak | Hardware does not know | Page-owner/SLUB |

---

# Topic 01 Deep Dive — ARM64 Address-Type References

## ARM64 Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/mmu.c` | ARM64 MMU/mapping |
| `arch/arm64/mm/fault.c` | ARM64 fault |
| `arch/arm64/mm/proc.S` | CPU switch/MMU helpers |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table helpers |
| `arch/arm64/include/asm/tlbflush.h` | ARM64 TLB |
| `arch/arm64/include/asm/memory.h` | ARM64 address layout |
| `arch/arm64/kernel/head.S` | Early MMU setup |

## Kernel Helpers

| Helper | Role |
|---|---|
| `virt_to_phys` | Kernel virtual to physical |
| `phys_to_virt` | Physical to kernel virtual |
| `virt_to_page` | Virtual to page |
| `page_address` | Page to virtual |
| `page_to_pfn` | Page to PFN |
| `pfn_to_page` | PFN to page |
| `vmalloc_to_page` | vmalloc virtual to page |
| `dma_to_phys` | DMA to physical where supported |

## User-Space APIs

| API | Role |
|---|---|
| `getauxval(AT_HWCAP)` | ARM64 hardware capabilities |
| `getauxval(AT_HWCAP2)` | ARM64 secondary capabilities |
| `uname(2)` | Architecture |
| `/proc/self/maps` | VMA mapping |
| `/proc/self/pagemap` | PFN/present/swap |
| `/proc/self/status` | Process state |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| Virtual address | CPU instruction | Linux VMA |
| TTBR0/TTBR1 | MMU uses | Linux configures |
| ASID | MMU uses | Linux assigns |
| TLB | Hardware caches | Linux invalidates |
| PTE/PFN | MMU uses | Linux writes/allocates |
| DMA address | Device/SMMU | Linux DMA API |
| IOVA | SMMU input | Linux IOMMU mapping |
| MMIO | Device memory | Linux ioremap |

---

# Topic 02 Deep Dive — ARM64 MMU Sysreg References

## ARM64 Sources

| Source | Role |
|---|---|
| `arch/arm64/mm/mmu.c` | ARM64 MMU setup |
| `arch/arm64/mm/fault.c` | ARM64 fault |
| `arch/arm64/mm/proc.S` | CPU MMU switch |
| `arch/arm64/include/asm/sysreg.h` | Sysreg macros |
| `arch/arm64/include/asm/pgtable.h` | Page-table helpers |
| `arch/arm64/include/asm/tlbflush.h` | TLB helpers |
| `arch/arm64/kernel/head.S` | Early MMU setup |

## Sysregs

| Register | Role |
|---|---|
| `TTBR0_EL1` | User table base + ASID |
| `TTBR1_EL1` | Kernel table base |
| `TCR_EL1` | Translation control |
| `MAIR_EL1` | Memory attributes |
| `SCTLR_EL1` | System control |
| `ID_AA64MMFR0_EL1` | MMU feature support |
| `VBAR_EL1` | Exception vector |
| `CURRENT_EL` | Current exception level |
| `ESR_EL1` | Exception syndrome |
| `FAR_EL1` | Fault address |

## Kernel Helpers

| Helper | Role |
|---|---|
| `read_sysreg` | Read sysreg |
| `write_sysreg` | Write sysreg |
| `__flush_tlb_*` | TLB invalidation |
| `__tlbi` | TLBI operation |
| `cpu_switch_mm` | Switch MMU context |
| `__cpu_do_switch_mm` | Architecture switch |

## Hardware Versus Software

| Item | ARM hardware | Linux software |
|---|---|---|
| TTBR0/TTBR1 | MMU uses | Linux configures |
| ASID | MMU uses | Linux assigns/reuses |
| TCR | MMU uses | Linux configures |
| MAIR | MMU uses | Linux configures |
| SCTLR | MMU control | Linux configures |
| ID_AA64MMFR0 | CPU reports | Linux detects |
| TLB | Hardware caches | Linux invalidates |
| ESR/FAR | CPU reports | Linux fault handler |
