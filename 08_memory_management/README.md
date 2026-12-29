# 08 — Linux Memory Management: Detailed Index

This is the master index for the memory-management module. It defines the
learning sequence before any topic is explored in detail.

The module will study one topic at a time. For every topic we will produce:

- A detailed Markdown explanation.
- A code example or controlled experiment.
- A function reference map.
- A source-code trace.
- A hardware/software boundary table.
- ARM-specific behavior where the topic depends on ARM hardware.
- A review checklist and next-topic handoff.

> Current status: index only. Topic exploration starts with Topic 01 after
> this index is approved.

---

# 1. Module Goal

Understand Linux memory management from hardware address translation to
kernel allocation, page faults, page cache, reclaim, swapping, protection,
and memory isolation.

The final outcome is to be able to:

- Explain virtual address to physical address translation.
- Explain ARM64 MMU and translation-table behavior.
- Trace a page fault from user-space access to Linux handler.
- Distinguish virtual memory, physical memory, page frames, and pages.
- Choose `kmalloc`, `vmalloc`, `alloc_pages`, DMA APIs, and `ioremap`
  correctly.
- Explain buddy allocator, SLUB, zones, NUMA, and per-CPU allocation.
- Explain page cache, reclaim, LRU, swapping, zswap, and compaction.
- Explain huge pages, transparent huge pages, KSM, memory cgroups, and OOM.
- Separate hardware behavior from Linux software policy.
- Identify ARM-specific hardware dependencies and portable Linux logic.

---

# 2. Hardware/Software Boundary

Memory management is a combined hardware/software system.

| Layer | What it does | Examples |
|---|---|---|
| CPU hardware | Performs address translation and access checks | ARM64 MMU, translation tables, TLB, ASID |
| Cache hardware | Caches instructions/data and maintains cache state | L1/L2 caches, cache-line behavior |
| SoC hardware | Provides memory controllers and I/O buses | DRAM controller, interconnect, DMA engine |
| IOMMU/SMMU hardware | Translates device DMA addresses | ARM SMMU, stream IDs, page tables |
| Linux architecture code | Programs hardware and handles architecture faults | ARM64 MMU setup, TLB invalidation, page-table helpers |
| Linux generic MM | Implements virtual memory policy and allocation | VMAs, page faults, buddy, SLUB, reclaim |
| Device drivers | Requests DMA and maps device memory | DMA APIs, `ioremap`, coherent mappings |
| User-space libraries | Requests memory and uses Linux interfaces | `malloc`, `mmap`, `brk`, `munmap` |

## ARM-Specific Hardware

ARM64 hardware concepts that affect Linux memory:

- MMU and translation tables
- EL0, EL1, EL2, and EL3 privilege levels
- 4K, 16K, and 64K kernel/page granules
- 4-level or 5-level translation-table layouts
- TTBR0 for user-space translations
- TTBR1 for kernel-space translations
- ASID for user address-space separation
- TLB and TLB invalidation
- Cache maintenance instructions
- Memory attributes: Normal, Device, and Write-Back/Write-Through
- DMA coherency and cache-coherency extensions
- SMMU/IOMMU device address translation
- Huge pages and contiguous translation-table entries
- KASAN/KASLR and kernel address-space protections

## Linux Software

Linux software concepts that do not belong to the ARM hardware:

- `vm_area_struct` and VMA policy
- Page-fault policy
- Demand paging
- Buddy allocator
- SLUB allocator
- Zone selection
- NUMA policy
- Page cache
- LRU and reclaim
- Swapping
- zswap
- Compaction
- THP policy
- KSM policy
- Memory cgroups
- OOM selection
- `mmap`, `brk`, and user-space allocation policy

The same Linux generic logic can run on x86, ARM64, RISC-V, and other
architectures. ARM-specific code supplies hardware operations and architecture
rules.

---

# 3. Learning Sequence

The topics must be explored in this order.

| # | Topic | Why this order |
|---|---|---|
| 01 | Memory mental model and address types | Establish virtual, physical, DMA, and device-address vocabulary |
| 02 | ARM64 MMU and address translation | Understand hardware translation before Linux page faults |
| 03 | Page-table formats and Linux page-table helpers | Connect ARM hardware tables to Linux generic structures |
| 04 | Process address spaces and VMAs | Understand user/kernel mappings and `vm_area_struct` |
| 05 | Page faults and demand paging | Trace a real fault from CPU to Linux handler |
| 06 | Physical page frames and buddy allocator | Understand allocation of physical pages |
| 07 | Zones, NUMA, and memory topology | Understand physical-memory classification and placement |
| 08 | SLAB/SLUB/SLOB and `kmalloc` | Understand small kernel object allocation |
| 09 | Allocation API selection | Compare `kmalloc`, `vmalloc`, `alloc_pages`, `kvmalloc` |
| 10 | `ioremap`, device memory, and DMA mappings | Distinguish CPU memory, device memory, and DMA addresses |
| 11 | Page cache and file-backed memory | Understand file I/O and `mmap` interaction |
| 12 | Reclaim, LRU, and writeback | Understand memory pressure and page eviction |
| 13 | Swapping and zswap | Understand anonymous-page storage and compression |
| 14 | Compaction and fragmentation | Understand movable pages and high-order allocation |
| 15 | Huge pages and THP | Understand large mappings and ARM contig-pte behavior |
| 16 | KSM | Understand shared identical pages |
| 17 | Memory cgroups | Understand accounting and controller limits |
| 18 | OOM killer | Understand failure selection under severe pressure |
| 19 | Protection, isolation, and kernel hardening | Understand permissions, KASLR, KASAN, and isolation |
| 20 | Debugging, profiling, and review | Integrate tools and source traces |

---

# 4. Detailed Topic Index

## Topic 01 — Memory Mental Model and Address Types

**Goal:** Build the vocabulary needed for every later topic.

### Concepts

- Virtual address
- Physical address
- Kernel virtual address
- User virtual address
- Page frame number
- Page
- Page frame
- DMA address
- Bus address
- I/O address
- Device memory
- Cacheable versus non-cacheable memory
- Access permissions

### ARM Hardware Insight

- ARM64 CPU uses virtual addresses for instruction/data accesses.
- MMU translates virtual addresses to physical addresses.
- Device registers are normally mapped with Device memory attributes.
- Normal RAM is mapped with Normal cacheable attributes.
- DMA addresses are not always identical to CPU physical addresses.
- IOMMU/SMMU can translate device DMA addresses.

### Linux Software Insight

- Linux creates virtual address spaces.
- Linux assigns VMAs to user address ranges.
- Linux uses page structures for physical pages.
- Linux uses DMA APIs to obtain device-safe addresses.
- Linux uses `ioremap` to map device registers into kernel virtual space.

### Planned Code File

`examples/01_address_types.c`

### Planned Function/Source References

- `mmap`, `munmap`, `brk`
- `getpagesize`
- `/proc/self/maps`
- `/proc/iomem`
- `/proc/self/pagemap`
- `dma_map_*`
- `ioremap`

### Deliverables

- Address-type diagram.
- User-space virtual address example.
- `/proc/self/maps` explanation.
- ARM hardware/software boundary table.

---

## Topic 02 — ARM64 MMU and Address Translation

**Goal:** Understand how ARM64 hardware converts virtual addresses.

### Concepts

- MMU
- Translation table walk
- TTBR0/TTBR1
- ASID
- TLB
- TLB invalidation
- Page granule
- Translation fault
- Permission fault
- Alignment fault
- Kernel/user address ranges
- EL0/EL1 privilege

### ARM Hardware Insight

- ARM64 MMU performs translation for CPU accesses.
- TTBR0 normally maps user-space addresses.
- TTBR1 normally maps kernel-space addresses.
- ASID separates user address spaces without flushing all TLB entries.
- TLB caches translation results.
- A translation-table change requires correct TLB invalidation.
- 4K, 16K, and 64K granules change table layout and page size.
- ARM64 supports 4-level and 5-level translation-table configurations.

### Linux Software Insight

- Linux selects page-table formats from kernel configuration.
- Linux writes page-table entries.
- Linux invalidates TLB entries after mapping changes.
- Linux handles translation faults.
- Linux selects TTBR0/TTBR1 use according to architecture design.
- Linux generic MM policy uses architecture helpers.

### Planned Code File

`examples/02_arm64_translation_trace.c`

### Planned Function/Source References

- `arch/arm64/mm/fault.c`
- `arch/arm64/mm/mmu.c`
- `arch/arm64/mm/proc.S`
- `arch/arm64/include/asm/pgtable.h`
- `arch/arm64/include/asm/tlbflush.h`
- `cpu_switch_mm`
- `__cpu_do_switch_mm`
- `__tlbi`
- `flush_tlb_*`

### Deliverables

- ARM64 translation diagram.
- TTBR0/TTBR1/ASID explanation.
- TLB invalidation trace.
- Hardware versus Linux policy table.

---

## Topic 03 — Page-Table Formats and Linux Page-Table Helpers

**Goal:** Connect ARM64 hardware page tables to Linux generic page-table types.

### Concepts

- PGD
- P4D
- PUD
- PMD
- PTE
- Page-table entry
- Page-table walk
- Block mappings
- Page mappings
- Contiguous PTE
- Huge-page entry
- Page-table lock
- `pte_*` helpers
- `pmd_*` helpers

### ARM Hardware Insight

- ARM64 page-table entries contain permissions, attributes, and flags.
- A block entry can map a large contiguous range.
- Contiguous PTE entries reduce TLB pressure.
- Device memory attributes must be correct.
- Translation-table entries are architecture-specific.

### Linux Software Insight

- Linux uses generic page-table abstractions.
- Architecture code implements `pte_*`, `pmd_*`, and related helpers.
- Linux generic MM calls architecture helpers.
- Linux page-table flags are translated into ARM64 entry bits.
- Linux tracks page-table ownership and locking.

### Planned Code File

`examples/03_page_table_flags.c`

### Planned Function/Source References

- `pgd_offset`
- `p4d_offset`
- `pud_offset`
- `pmd_offset`
- `pte_offset_map`
- `pte_present`
- `pte_dirty`
- `pte_accessed`
- `set_pte`
- `ptep_set_access_flags`
- `arch/arm64/include/asm/pgtable.h`
- `arch/arm64/mm/trans_pgd.c`

### Deliverables

- PGD-to-PTE walk diagram.
- ARM64 entry-bit map.
- Linux helper trace.
- 4K/16K/64K granule comparison.

---

## Topic 04 — Process Address Spaces and VMAs

**Goal:** Understand user and kernel virtual address layouts.

### Concepts

- `mm_struct`
- `vm_area_struct`
- VMA flags
- Code/data/heap/stack mappings
- Anonymous mapping
- File-backed mapping
- Shared/private mapping
- `mmap`
- `brk`
- `munmap`
- Address-space layout randomization
- Kernel address space

### ARM Hardware Insight

- ARM64 user and kernel translation are selected through TTBR0/TTBR1.
- ASID identifies user address spaces.
- Kernel mappings are normally global or otherwise protected.
- Hardware permissions enforce execute/read/write restrictions.

### Linux Software Insight

- `mm_struct` represents a process address space.
- `vm_area_struct` describes a contiguous policy region.
- Linux VMA flags determine fault behavior.
- Linux generic MM decides mapping policy.
- Linux uses VMA trees/rbtrees and Maple Tree depending on kernel release.
- Linux performs `mmap`/`brk` policy and range validation.

### Planned Code File

`examples/04_vma_map.c`

### Planned Function/Source References

- `do_mmap`
- `vm_mmap`
- `do_brk_flags`
- `vm_area_alloc`
- `vm_area_add_anon_vma`
- `find_vma`
- `vma_lookup`
- `mm_struct`
- `vm_area_struct`
- `sys_mmap`
- `sys_munmap`

### Deliverables

- `/proc/self/maps` parser.
- VMA policy diagram.
- User/kernel address layout.
- ARM TTBR0/TTBR1 connection.

---

## Topic 05 — Page Faults and Demand Paging

**Goal:** Trace a real fault from CPU exception to Linux handler.

### Concepts

- Page fault
- Minor fault
- Major fault
- Demand paging
- Copy-on-write
- Anonymous page
- File-backed page
- Stack growth
- Access violation
- Instruction fetch fault
- Execute permission
- `do_page_fault`
- `handle_mm_fault`

### ARM Hardware Insight

- ARM64 MMU raises a translation/permission fault.
- ESR/FAR registers identify fault syndrome and address.
- Fault type depends on instruction/data, read/write, and privilege.
- Hardware reports the fault; Linux decides policy.

### Linux Software Insight

- Architecture fault entry identifies the fault.
- Linux selects user or kernel fault handling.
- Linux finds the VMA.
- Linux checks permissions.
- Linux allocates or loads a page.
- Linux handles copy-on-write.
- Linux sends a signal on invalid access.

### Planned Code File

`examples/05_page_fault.c`

### Planned Function/Source References

- `arch/arm64/mm/fault.c`: `do_page_fault`, `do_mem_abort`
- `handle_mm_fault`
- `__handle_mm_fault`
- `do_fault`
- `do_anonymous_page`
- `do_cow_fault`
- `do_swap_page`
- `do_wp_page`
- `vmf_insert_pfn`
- `page_add_new_anon_rmap`
- `vm_fault`

### Deliverables

- Fault call-flow diagram.
- Controlled minor/major fault experiment.
- ARM ESR/FAR explanation.
- Invalid access and signal trace.

---

## Topic 06 — Physical Page Frames and Buddy Allocator

**Goal:** Understand allocation of physical pages.

### Concepts

- Page frame
- `struct page`
- Buddy allocator
- Order
- Free area
- Coalescing
- Splitting
- High-order allocation
- Fragmentation
- Per-CPU pages
- `alloc_pages`
- `__alloc_pages`

### ARM Hardware Insight

- Physical RAM is divided into page frames.
- ARM64 CPU sees physical addresses after translation.
- DMA controllers and SMMU may require contiguous physical pages.
- Cache coherency affects DMA mappings.

### Linux Software Insight

- Linux buddy allocator manages free page blocks.
- Order `n` allocates `2^n` contiguous pages.
- The buddy allocator splits/coalesces blocks.
- Zone and migration restrictions affect allocation.
- Allocation flags control behavior and fallback.

### Planned Code File

`examples/06_buddy_demo.c`

### Planned Function/Source References

- `alloc_pages`
- `__alloc_pages`
- `__alloc_pages_nodemask`
- `get_page_from_freelist`
- `rmqueue`
- `__rmqueue`
- `__rmqueue_smallest`
- `free_pages`
- `__free_pages`
- `__free_one_page`
- `mm/page_alloc.c`
- `/proc/buddyinfo`

### Deliverables

- Buddy split/coalesce diagram.
- Allocation-order experiment.
- `/proc/buddyinfo` parser.
- Fragmentation explanation.

---

## Topic 07 — Zones, NUMA, and Memory Topology

**Goal:** Understand physical-memory classification and placement.

### Concepts

- DMA zone
- DMA32 zone
- Normal zone
- Highmem
- Movable zone
- Node
- NUMA
- Distance
- CPU-to-node
- Memory policy
- `cpuset`
- Zone fallback
- `zone_type`

### ARM Hardware Insight

- ARM SoCs may have DRAM at multiple physical ranges.
- Some DMA engines require low physical addresses.
- SMMU may translate device addresses.
- NUMA is less common on mobile ARM but common on server ARM.
- Memory controllers and interconnect topology affect latency.

### Linux Software Insight

- Linux classifies physical memory into zones.
- Linux selects nodes and zones by allocation flags.
- Linux applies NUMA policy.
- Linux can fallback across zones/nodes.
- Linux tracks zone watermarks and free memory.

### Planned Code File

`examples/07_zone_numa_info.c`

### Planned Function/Source References

- `alloc_pages_node`
- `__alloc_pages_nodemask`
- `get_page_from_freelist`
- `node_zonelist`
- `zonelist`
- `numa_mem_id`
- `cpuset_mems_allowed`
- `memory_policy`
- `/proc/zoneinfo`
- `/proc/numa_maps`
- `/sys/devices/system/node`

### Deliverables

- Zone topology diagram.
- NUMA node map.
- `/proc/zoneinfo` parser.
- ARM DMA-zone insight.

---

## Topic 08 — SLAB, SLUB, SLOB, and `kmalloc`

**Goal:** Understand small kernel object allocation.

### Concepts

- SLAB
- SLUB
- SLOB
- Cache
- Object
- Slab
- Partial list
- Per-CPU freelist
- Alignment
- Size classes
- `kmalloc`
- `kfree`
- `kmem_cache_create`

### ARM Hardware Insight

- ARM64 cache-line size affects per-CPU cache behavior.
- Alignment requirements differ by hardware and kernel configuration.
- DMA-capable allocations may need physical continuity.

### Linux Software Insight

- SLUB is the common modern allocator.
- SLAB/SLOB are historical or configuration alternatives.
- `kmalloc` uses size classes and caches.
- `kfree` returns memory to the correct cache.
- `kmem_cache` manages repeated object types.

### Planned Code File

`examples/08_kmalloc_cache.c`

### Planned Function/Source References

- `kmalloc`
- `kfree`
- `__kmalloc`
- `kmem_cache_alloc`
- `kmem_cache_free`
- `kmem_cache_create`
- `kmem_cache_destroy`
- `slab_alloc`
- `slab_free`
- `mm/slub.c`
- `/proc/slabinfo`

### Deliverables

- SLUB object lifecycle.
- `kmalloc` size-class trace.
- `kmem_cache` experiment.
- SLAB/SLUB/SLOB comparison.

---

## Topic 09 — Allocation API Selection

**Goal:** Choose the correct allocation API for the required memory property.

### Concepts

- `kmalloc`
- `kfree`
- `vmalloc`
- `vfree`
- `alloc_pages`
- `__free_pages`
- `kvmalloc`
- `kvfree`
- `get_free_page`
- GFP flags
- Contiguous physical memory
- Virtual continuity
- Atomic allocation
- Sleeping allocation

### ARM Hardware Insight

- DMA engines often require physically contiguous buffers.
- `vmalloc` virtual continuity does not imply physical continuity.
- IOMMU/SMMU can allow scattered pages to appear contiguous to a device.
- Cache coherency and alignment affect DMA buffers.

### Linux Software Insight

- `kmalloc` is for small, common kernel allocations.
- `vmalloc` provides virtual continuity, not physical continuity.
- `alloc_pages` gives physical page frames.
- `kvmalloc` chooses kmalloc or vmalloc.
- GFP flags control sleep, atomicity, zone, and fallback behavior.

### Planned Code File

`examples/09_allocation_api_compare.c`

### Planned Function/Source References

- `kmalloc`
- `kfree`
- `vmalloc`
- `vfree`
- `alloc_pages`
- `free_pages`
- `kvmalloc`
- `kvfree`
- `__get_free_pages`
- `GFP_KERNEL`
- `GFP_ATOMIC`
- `GFP_DMA`
- `GFP_DMA32`

### Deliverables

- Allocation API decision table.
- Physical versus virtual continuity experiment.
- GFP flag explanation.
- ARM DMA compatibility table.

---

## Topic 10 — `ioremap`, Device Memory, and DMA Mapping

**Goal:** Distinguish CPU memory, device registers, and DMA addresses.

### Concepts

- `ioremap`
- `iounmap`
- `devm_ioremap`
- MMIO
- Device memory
- DMA address
- CPU physical address
- IOVA
- Coherent DMA
- Streaming DMA
- DMA mapping
- SMMU/IOMMU
- Cache coherency
- Bounce buffer

### ARM Hardware Insight

- ARM device registers use Device memory attributes.
- DMA devices use bus/DMA addresses.
- SMMU translates device addresses to physical addresses.
- Cache coherency may be hardware-managed or driver-managed.
- Cache maintenance is required for non-coherent DMA.

### Linux Software Insight

- `ioremap` maps device registers into kernel virtual address space.
- DMA APIs convert CPU memory to DMA addresses.
- DMA mapping creates IOVA mappings for SMMU/IOMMU.
- Coherent DMA APIs allocate coherent memory.
- Streaming DMA APIs map/unmap per operation.
- Linux DMA API abstracts architecture details.

### Planned Code File

`examples/10_dma_mapping_demo.c`

### Planned Function/Source References

- `ioremap`
- `iounmap`
- `devm_ioremap_resource`
- `dma_alloc_coherent`
- `dma_free_coherent`
- `dma_map_single`
- `dma_unmap_single`
- `dma_map_sg`
- `dma_unmap_sg`
- `dma_sync_single_for_device`
- `dma_sync_single_for_cpu`
- `arm64_iommu_dma_ops`
- `drivers/iommu/arm/`
- `arch/arm64/mm/ioremap.c`

### Deliverables

- CPU/DMA/IOVA address diagram.
- Coherent versus streaming DMA comparison.
- SMMU/IOMMU trace.
- Cache-maintenance explanation.

---

## Topic 11 — Page Cache and File-Backed Memory

**Goal:** Understand file-backed memory and page-cache interaction.

### Concepts

- Page cache
- `struct page`
- File mapping
- `mmap`
- Dirty page
- Writeback
- Readahead
- Fault-around
- File offset
- Shared mapping
- Private mapping
- DAX

### ARM Hardware Insight

- ARM cache behavior affects page-cache visibility.
- DMA from/to file-backed pages requires cache handling.
- DAX bypasses page cache and uses direct storage mappings.

### Linux Software Insight

- Page cache stores file data in pages.
- `mmap` can map file pages into user virtual memory.
- A file page fault loads or inserts cache pages.
- Dirty pages are later written back.
- Readahead predicts future file reads.
- Linux VFS coordinates file-backed page access.

### Planned Code File

`examples/11_page_cache_mmap.c`

### Planned Function/Source References

- `filemap_fault`
- `page_cache_ra_unbounded`
- `filemap_get_page`
- `find_get_page`
- `folio_lock`
- `folio_wait_stable`
- `generic_file_read_iter`
- `generic_file_write_iter`
- `do_mmap`
- `filemap_map_pages`
- `mm/filemap.c`
- `mm/memory.c`

### Deliverables

- File `mmap` fault trace.
- Page-cache lifecycle.
- Dirty/writeback experiment.
- DAX comparison.

---

## Topic 12 — Reclaim, LRU, and Writeback

**Goal:** Understand memory pressure and page eviction.

### Concepts

- Reclaim
- LRU
- Active/inactive lists
- Folio
- Refault
- Reclaim scanning
- Watermarks
- Direct reclaim
- Background reclaim
- Writeback
- Dirty throttling
- Swap pressure

### ARM Hardware Insight

- ARM SoC memory capacity affects pressure behavior.
- DMA buffers may pin memory.
- Cache pressure interacts with page reuse.
- Large memory/NUMA systems may have different reclaim latency.

### Linux Software Insight

- Linux selects reclaimable pages.
- Linux tracks LRU generations/lists.
- Linux writes dirty file pages back.
- Linux can reclaim anonymous pages through swap.
- Linux uses watermarks and kswapd.
- Linux applies memory cgroup limits.

### Planned Code File

`examples/12_reclaim_observe.c`

### Planned Function/Source References

- `kswapd`
- `balance_pgdat`
- `shrink_node`
- `shrink_lruvec`
- `shrink_folio_list`
- `reclaim_pages`
- `folio_referenced`
- `folio_mkclean`
- `pageout`
- `wakeup_kswapd`
- `mm/vmscan.c`
- `/proc/meminfo`
- `/proc/vmstat`

### Deliverables

- Reclaim call-flow diagram.
- LRU observation.
- `/proc/vmstat` parser.
- Direct reclaim versus kswapd comparison.

---

## Topic 13 — Swapping and zswap

**Goal:** Understand anonymous-page storage and compression.

### Concepts

- Swap
- Swap entry
- Swap cache
- Swap-in
- Swap-out
- Swap table
- zswap
- Compression
- Pool
- ZRAM
- Anonymous page
- Memory pressure

### ARM Hardware Insight

- ARM systems may have no swap storage.
- eMMC/SSD swap latency affects responsiveness.
- Compression uses CPU instructions and memory bandwidth.
- zswap is software compression, not hardware memory compression.

### Linux Software Insight

- Linux writes anonymous pages to swap.
- Linux replaces a page with a swap entry.
- Linux reads pages back on fault.
- zswap compresses pages in RAM before storage.
- zram is a compressed block device.
- Swap policy depends on `swappiness`.

### Planned Code File

`examples/13_swap_zswap_info.c`

### Planned Function/Source References

- `do_swap_page`
- `swapin_readahead`
- `shrink_page_list`
- `add_to_swap`
- `__page_file_index`
- `get_swap_page`
- `put_swap_page`
- `zswap_store`
- `zswap_load`
- `mm/swap_state.c`
- `mm/memory.c`
- `mm/zswap.c`
- `/proc/swaps`
- `/proc/meminfo`

### Deliverables

- Swap-out/swap-in trace.
- zswap versus swap comparison.
- ARM storage-latency insight.
- Swappiness experiment.

---

## Topic 14 — Compaction and Fragmentation

**Goal:** Understand physical page movement and high-order allocation.

### Concepts

- External fragmentation
- Internal fragmentation
- Movable pages
- Unmovable pages
- Reclaimable pages
- Compaction
- Migration
- Migration table
- High-order allocation
- Contiguous pages

### ARM Hardware Insight

- DMA engines may require contiguous physical pages.
- SMMU/IOMMU can reduce physical-contiguity requirements.
- Cache coherency may complicate page movement.
- ARM server memory topology affects migration cost.

### Linux Software Insight

- Linux compaction moves movable pages.
- Linux isolates migration ranges.
- Linux migrates page mappings.
- Linux uses compaction for high-order allocations.
- Linux tracks movable/reclaimable/unmovable pages.

### Planned Code File

`examples/14_compaction_observe.c`

### Planned Function/Source References

- `compact_zone`
- `compact_zone_order`
- `try_to_compact_pages`
- `isolate_migratepages`
- `migrate_pages`
- `move_to_new_page`
- `isolate_freepages`
- `mm/compaction.c`
- `mm/migrate.c`
- `/proc/pagetypeinfo`
- `/proc/buddyinfo`

### Deliverables

- Compaction call-flow diagram.
- Fragmentation experiment.
- Movable/unmovable page table.
- ARM DMA-contiguity insight.

---

## Topic 15 — Huge Pages and THP

**Goal:** Understand large mappings and ARM contiguous entries.

### Concepts

- Huge page
- Transparent huge page
- PMD/PMD-size mapping
- PUD/PUD-size mapping
- Contiguous PTE
- THP split
- THP collapse
- Anonymous THP
- File THP
- HugeTLB
- Huge-page reservation

### ARM Hardware Insight

- ARM64 supports block mappings and contiguous PTE entries.
- Large mapping size depends on page granule.
- TLB entries can cover larger ranges.
- Contiguous entries reduce translation-table/TLB pressure.
- Hardware support and kernel configuration determine available sizes.

### Linux Software Insight

- Linux creates explicit huge pages through HugeTLB.
- Linux can transparently collapse pages into THP.
- Linux splits THP for faults or mapping changes.
- Linux generic MM selects policy.
- Architecture code creates ARM64 block/contiguous entries.

### Planned Code File

`examples/15_hugepage_thp.c`

### Planned Function/Source References

- `hugetlb_fault`
- `hugetlb_no_page`
- `alloc_huge_page`
- `collapse_huge_page`
- `split_huge_page`
- `do_huge_pmd_anonymous_page`
- `do_huge_pmd_wp_page`
- `pmd_trans_huge`
- `pmd_devmap`
- `/proc/meminfo`
- `/sys/kernel/mm/transparent_hugepage`

### Deliverables

- Huge-page mapping diagram.
- Explicit huge page experiment.
- THP collapse/split trace.
- ARM granule and contiguous-entry comparison.

---

## Topic 16 — KSM

**Goal:** Understand sharing identical anonymous pages.

### Concepts

- KSM
- Stable tree
- Unstable tree
- Page checksum
- Merge
- Copy-on-write
- Shared page
- KSM scan
- Memory savings
- CPU cost

### ARM Hardware Insight

- ARM64 hardware performs normal page-table access checks.
- KSM merge uses copy-on-write page-table behavior.
- ASID/TLB behavior applies after KSM mapping changes.

### Linux Software Insight

- KSM scans anonymous pages.
- KSM compares identical page contents.
- KSM merges pages with copy-on-write.
- A write to a merged page creates a private page.
- KSM policy is process/configuration dependent.

### Planned Code File

`examples/16_ksm_share.c`

### Planned Function/Source References

- `ksm_scan_thread`
- `ksm_do_scan`
- `cmp_and_merge_page`
- `try_to_merge_one_page`
- `ksm_madvise`
- `ksm_might_need_to_copy`
- `mm/ksm.c`
- `/sys/kernel/mm/ksm`

### Deliverables

- KSM stable/unstable tree diagram.
- Identical-page merge experiment.
- Copy-on-write write trace.
- CPU/memory tradeoff table.

---

## Topic 17 — Memory Cgroups

**Goal:** Understand memory accounting and controller limits.

### Concepts

- Memory cgroup
- Charge
- Uncharge
- Limit
- High limit
- Low limit
- Min limit
- Reclaim
- OOM
- Swap accounting
- Memory.current
- Memory.events
- Page ownership

### ARM Hardware Insight

- ARM memory topology influences reclaim and NUMA placement.
- Hardware memory capacity determines controller pressure.
- DMA buffers and device memory may require special accounting.

### Linux Software Insight

- Memory cgroups charge pages.
- Linux applies limits and reclaim.
- Linux reports memory.events.
- Linux can invoke cgroup OOM handling.
- Linux tracks page ownership and charge migration.

### Planned Code File

`examples/17_memcg_limit.c`

### Planned Function/Source References

- `mem_cgroup_charge`
- `mem_cgroup_uncharge`
- `mem_cgroup_try_charge`
- `mem_cgroup_calculate_protection`
- `mem_cgroup_reclaim`
- `mem_cgroup_oom`
- `memory.current`
- `memory.max`
- `memory.high`
- `memory.events`
- `mm/memcontrol.c`

### Deliverables

- Memory cgroup charge flow.
- Limit/reclaim/OOM experiment.
- `memory.events` parser.
- Controller hierarchy diagram.

---

## Topic 18 — OOM Killer

**Goal:** Understand failure selection under severe memory pressure.

### Concepts

- OOM
- OOM score
- Badness
- Killable process
- Memory cgroup OOM
- Global OOM
- OOM victim
- OOM replay
- OOM pause
- OOM event

### ARM Hardware Insight

- ARM systems with limited RAM are more likely to enter OOM.
- Embedded systems may lack swap.
- Device DMA buffers can consume pinned memory.
- SoC memory topology affects reclaim cost.

### Linux Software Insight

- Linux computes badness scores.
- Linux selects an OOM victim.
- Linux can kill at global or cgroup scope.
- Linux uses OOM score adjustment.
- Linux may retry allocation after kill.
- Linux reports OOM events.

### Planned Code File

`examples/18_oom_observe.c`

### Planned Function/Source References

- `out_of_memory`
- `select_bad_process`
- `oom_badness`
- `oom_kill_process`
- `mark_oom_victim`
- `mem_cgroup_oom`
- `oom_score_adj`
- `/proc/<pid>/oom_score`
- `/proc/<pid>/oom_score_adj`
- `mm/oom_kill.c`

### Deliverables

- OOM victim-selection flow.
- OOM score experiment.
- Cgroup OOM comparison.
- Safe disposable-VM procedure.

---

## Topic 19 — Protection, Isolation, and Kernel Hardening

**Goal:** Understand memory permissions and kernel isolation.

### Concepts

- NX/XN
- Execute permission
- Read/write permission
- Privilege separation
- KASLR
- KASAN
- KFENCE
- KMSAN
- UBSAN
- Kernel page-table isolation
- PAN/PXN
- SMEP/SMAP equivalents
- User/kernel address separation
- DMA isolation
- IOMMU isolation

### ARM Hardware Insight

- ARM64 XN marks memory non-executable.
- PAN prevents kernel access to user memory without explicit access.
- PXN prevents privileged execution from user mappings.
- Hardware permissions enforce read/write/execute.
- SMMU isolates device DMA.
- KASLR uses randomized kernel layout.

### Linux Software Insight

- Linux sets page-table permissions.
- Linux configures KASLR.
- Linux uses KASAN/KFENCE/KMSAN for diagnostics.
- Linux uses kernel page-table isolation.
- Linux sets up IOMMU domains.
- Linux uses DMA API and SMMU policy.

### Planned Code File

`examples/19_protection_probe.c`

### Planned Function/Source References

- `set_memory_ro`
- `set_memory_rw`
- `set_memory_nx`
- `set_memory_x`
- `arm64_apply_bp_hardening`
- `kaslr`
- `kasan`
- `kfence`
- `kmsan`
- `arch/arm64/mm/mmu.c`
- `arch/arm64/mm/fault.c`
- `security/`
- `drivers/iommu/`

### Deliverables

- Permission matrix.
- ARM PAN/PXN/XN explanation.
- KASAN/KFENCE comparison.
- SMMU isolation diagram.

---

## Topic 20 — Debugging, Profiling, and Review

**Goal:** Integrate memory analysis tools and source traces.

### Concepts

- `/proc/meminfo`
- `/proc/zoneinfo`
- `/proc/buddyinfo`
- `/proc/vmstat`
- `/proc/pagetypeinfo`
- `/proc/<pid>/smaps`
- `/proc/<pid>/pagemap`
- `perf`
- `ftrace`
- BPF
- KASAN
- KFENCE
- Lockdep
- Page-owner
- SLUB debug
- OOM logs
- Memory leak analysis

### ARM Hardware Insight

- ARM cache misses and memory bandwidth affect performance.
- NUMA topology matters on server ARM.
- DMA and SMMU mappings affect I/O latency.
- ARM page granule affects TLB and table behavior.

### Linux Software Insight

- Linux exposes counters and procfs/sysfs.
- Linux tracing can observe faults, allocation, reclaim, and compaction.
- KASAN/KFENCE detect memory bugs.
- perf can profile allocation and page faults.
- BPF can attach to tracepoints and kprobes.

### Planned Code File

`examples/20_memory_probe.c`

### Planned Script

`scripts/inspect_memory.sh`

### Planned Function/Source References

- `page_fault` tracepoint
- `kmem_alloc` tracepoint
- `kmem_free` tracepoint
- `mm_page_alloc` tracepoint
- `mm_page_free` tracepoint
- `vmscan` tracepoints
- `compaction` tracepoints
- `perf mem`
- `perf record -e page-faults`
- `bpftrace`
- `ftrace`

### Deliverables

- Memory inspection script.
- Fault/allocation/reclaim trace.
- Performance measurement checklist.
- Final source-code map.

---

# 5. Planned Folder Structure

```text
08_memory_management/
├── README.md
├── notes/
│   ├── 01_memory_model.md
│   ├── 02_arm64_mmu.md
│   ├── 03_page_tables.md
│   ├── 04_address_spaces_vmas.md
│   ├── 05_page_faults.md
│   ├── 06_buddy_allocator.md
│   ├── 07_zones_numa.md
│   ├── 08_slub_kmalloc.md
│   ├── 09_allocation_apis.md
│   ├── 10_ioremap_dma.md
│   ├── 11_page_cache.md
│   ├── 12_reclaim_lru.md
│   ├── 13_swap_zswap.md
│   ├── 14_compaction.md
│   ├── 15_hugepages_thp.md
│   ├── 16_ksm.md
│   ├── 17_memcg.md
│   ├── 18_oom.md
│   ├── 19_protection_isolation.md
│   └── 20_debugging_profiling.md
├── diagrams/
│   ├── hardware_software_boundary.md
│   ├── arm64_translation.md
│   ├── page_fault_flow.md
│   ├── allocation_flow.md
│   ├── reclaim_flow.md
│   └── dma_iova_flow.md
├── examples/
│   ├── 01_address_types.c
│   ├── 02_arm64_translation_trace.c
│   ├── 03_page_table_flags.c
│   ├── 04_vma_map.c
│   ├── 05_page_fault.c
│   ├── 06_buddy_demo.c
│   ├── 07_zone_numa_info.c
│   ├── 08_kmalloc_cache.c
│   ├── 09_allocation_api_compare.c
│   ├── 10_dma_mapping_demo.c
│   ├── 11_page_cache_mmap.c
│   ├── 12_reclaim_observe.c
│   ├── 13_swap_zswap_info.c
│   ├── 14_compaction_observe.c
│   ├── 15_hugepage_thp.c
│   ├── 16_ksm_share.c
│   ├── 17_memcg_limit.c
│   ├── 18_oom_observe.c
│   ├── 19_protection_probe.c
│   └── 20_memory_probe.c
├── scripts/
│   └── inspect_memory.sh
├── references.md
└── qa/
    └── topic_review_questions.md
```

---

# 6. Per-Topic Exploration Template

Every topic exploration will follow this exact format:

1. Learning goal
2. Hardware/software boundary
3. ARM-specific behavior
4. Linux software behavior
5. Concepts and terminology
6. Source-code map
7. Function reference map
8. Call/data-flow trace
9. Code example
10. Controlled experiment
11. Observed output
12. Common mistakes
13. Debugging checklist
14. Review questions
15. Next-topic handoff

This prevents the module from becoming a collection of unrelated notes.

---

# 7. Source-Code Map

Typical Linux source locations:

| Area | Source |
|---|---|
| Generic memory management | `mm/` |
| Page allocation | `mm/page_alloc.c` |
| Page faults | `mm/memory.c` |
| File mapping/page cache | `mm/filemap.c` |
| Reclaim | `mm/vmscan.c` |
| Swap | `mm/swap_state.c`, `mm/memory.c` |
| Compaction | `mm/compaction.c` |
| Migration | `mm/migrate.c` |
| SLUB | `mm/slub.c` |
| Memory cgroups | `mm/memcontrol.c` |
| OOM | `mm/oom_kill.c` |
| KSM | `mm/ksm.c` |
| zswap | `mm/zswap.c` |
| ARM64 MMU/fault | `arch/arm64/mm/` |
| ARM64 page-table helpers | `arch/arm64/include/asm/pgtable.h` |
| ARM64 TLB | `arch/arm64/include/asm/tlbflush.h` |
| DMA/IOMMU | `drivers/iommu/`, `arch/arm64/` |
| Generic interfaces | `include/linux/mm.h`, `include/linux/mm_types.h` |
| Allocation interfaces | `include/linux/slab.h`, `include/linux/gfp.h` |
| DMA interfaces | `include/linux/dma-mapping.h` |

Exact paths and function names change with kernel release. Every topic will
name the kernel version used for its source trace.

---

# 8. ARM Hardware vs Linux Logic Matrix

| Question | Hardware answer | Linux software answer |
|---|---|---|
| Who translates virtual to physical? | ARM64 MMU | Linux writes translation tables |
| Who detects page fault? | ARM64 CPU/MMU | Linux architecture fault handler and generic MM |
| Who decides page allocation policy? | Hardware has no allocation policy | Linux buddy allocator/zone policy |
| Who decides which VMA owns an address? | Hardware only reports fault address | Linux VMA lookup |
| Who decides demand paging? | Hardware raises fault | Linux loads/allocates page |
| Who decides reclaim? | Hardware reports pressure indirectly | Linux kswapd/direct reclaim |
| Who decides swap? | Hardware cannot choose swap | Linux swap policy |
| Who decides DMA address? | DMA engine/SMMU hardware uses address | Linux DMA API creates mapping |
| Who decides cache maintenance? | Cache hardware executes operations | Linux DMA API/driver chooses maintenance |
| Who decides KSM sharing? | Hardware supports page-table access | Linux scans and merges pages |
| Who decides OOM victim? | Hardware cannot choose process | Linux OOM score and kill policy |
| Who enforces permissions? | ARM64 MMU permissions | Linux sets page-table permissions |

---

# 9. Topic Exploration Rules

For every topic:

- Use one kernel version consistently.
- Separate hardware behavior from Linux policy.
- Identify ARM-specific behavior explicitly.
- Identify portable Linux behavior.
- Trace one real call or data path.
- Run a controlled example where possible.
- Explain the observed output.
- Record function names and source paths.
- Mark uncertain behavior as version-dependent.
- Do not run destructive OOM or memory-pressure tests on a host system.
- Use a disposable VM for kernel-level memory experiments.

---

# 10. Current Status

**Current phase:** `08_memory_management` index

**Current topic:** Memory management module reviewed — all 20 topics

**Next step:** Stay on memory management for deeper topic review,
or move to `09_system_calls_and_user_kernel_boundary/`.

When Topic 01 is complete, the module will move to Topic 02 in sequence.
