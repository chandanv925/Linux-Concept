# Topic 01 Deep Dive — ARM64 Address Types and Hardware/Software Boundary

This deep dive extends Topic 01 with ARM64-specific address types,
user-space observability limits, kernel conversion helpers, and source traces.

---

# 1. ARM64 Address Types

ARM64 CPU instructions use virtual addresses.

The MMU:

```text
CPU virtual address
    -> TTBR0/TTBR1
    -> translation table
    -> PTE/block entry
    -> physical address
```

Address types:

| Address | ARM64/Linux meaning |
|---|---|
| EL0 virtual | User process virtual address |
| EL1 virtual | Kernel virtual address |
| TTBR0 virtual range | User address-space mappings |
| TTBR1 virtual range | Kernel address-space mappings |
| Physical | CPU/DRAM physical address |
| PFN | Physical page frame number |
| DMA/bus | Device address |
| IOVA | Device IOVA through SMMU |
| MMIO physical | Device register physical address |
| ioremap virtual | Kernel virtual address for MMIO |

---

# 2. TTBR0/TTBR1 and ASID

ARM64:

- TTBR0_EL1 normally maps user virtual addresses.
- TTBR1_EL1 normally maps kernel virtual addresses.
- ASID identifies user address-space context.
- TLB caches virtual-to-physical translations.

Linux:

- Creates user page tables.
- Creates kernel page tables.
- Configures TTBR0/TTBR1.
- Assigns/reuses ASID.
- Invalidates TLB.

Normal user space cannot read:

- TTBR0_EL1
- TTBR1_EL1
- ASID
- TLB entries
- ESR/FAR for kernel faults

The user-space deep example prints architecture/page size and pagemap evidence,
but it cannot prove TTBR/ASID/TLB state.

---

# 3. User-Space Observability

User space can observe:

- Virtual address
- `/proc/self/maps`
- `/proc/self/pagemap`
- Page size
- CPU architecture
- CPU feature strings
- `AT_HWCAP`
- Signal behavior

User space cannot directly observe:

- TTBR0/TTBR1
- ASID
- TLB contents
- PTE entries
- ESR/FAR for kernel faults
- SMMU domain tables

The deep example uses `getauxval(AT_HWCAP)` on ARM64.

On x86 WSL:

- `uname.machine=x86_64`
- ARM64 HWCAP unavailable
- ARM64 MMU state unavailable

---

# 4. Kernel Conversion Helpers

Kernel code can use:

| Helper | Meaning |
|---|---|
| `virt_to_phys` | Kernel virtual to physical |
| `phys_to_virt` | Physical to kernel virtual |
| `virt_to_page` | Kernel virtual to `struct page` |
| `page_address` | `struct page` to kernel virtual |
| `page_to_pfn` | `struct page` to PFN |
| `pfn_to_page` | PFN to `struct page` |
| `vmalloc_to_page` | vmalloc virtual to page |
| `dma_to_phys` | DMA address to physical where supported |

These helpers are architecture-dependent.

`virt_to_phys` is not valid for every virtual mapping:

- `vmalloc` uses non-direct mappings.
- `ioremap` maps device memory.
- `vmap` mappings may not be direct.
- DMA IOVA is not CPU physical.

Use `vmalloc_to_page` for vmalloc addresses.

---

# 5. Kernel Module Example

[`examples/01_kernel_address_types.c`](../examples/01_kernel_address_types.c)
is a loadable kernel module.

It:

- Allocates 256 bytes with `kmalloc`.
- Allocates 1 MiB with `vmalloc`.
- Uses `virt_to_phys` for kmalloc.
- Uses `phys_to_virt`.
- Uses `virt_to_page`.
- Uses `page_to_pfn`.
- Uses `pfn_to_page`.
- Uses `page_address`.
- Uses `vmalloc_to_page`.
- Holds allocations until unload.
- Frees with `kfree`/`vfree`.

The module does not:

- Read TTBR0/TTBR1.
- Read ASID.
- Read TLB.
- Read SMMU tables.
- ioremap arbitrary hardware.
- DMA-map a real device.

Build with complete kernel source:

```bash
cd examples
make modules
sudo insmod 01_kernel_address_types.ko
dmesg | tail
sudo rmmod 01_kernel_address_types
```

Current WSL headers lack complete Kbuild.

---

# 6. ARM64 Hardware/Software Trace

## Hardware

ARM64 hardware:

- Uses virtual address from CPU.
- Uses TTBR0/TTBR1.
- Uses ASID.
- Walks translation tables.
- Uses TLB.
- Applies PTE permissions/attributes.
- Raises fault.
- Uses SMMU for device IOVA.

## Linux Software

Linux:

- Creates VMAs.
- Writes page tables.
- Allocates physical pages.
- Assigns PFN.
- Creates DMA mappings.
- Sets permissions.
- Handles faults.
- Applies reclaim.
- Configures SMMU/IOMMU.

The hardware performs translation. Linux decides policy.

---

# 7. Source Trace

ARM64:

- `arch/arm64/mm/mmu.c`
- `arch/arm64/mm/fault.c`
- `arch/arm64/mm/proc.S`
- `arch/arm64/include/asm/pgtable.h`
- `arch/arm64/include/asm/tlbflush.h`
- `arch/arm64/include/asm/memory.h`
- `arch/arm64/kernel/head.S`

Generic Linux:

- `mm/mmap.c`
- `mm/memory.c`
- `mm/page_alloc.c`
- `mm/vmalloc.c`
- `include/linux/mm.h`
- `include/linux/mm_types.h`
- `include/linux/slab.h`
- `include/linux/vmalloc.h`
- `include/linux/dma-mapping.h`

Kernel helpers:

- `virt_to_phys`
- `phys_to_virt`
- `virt_to_page`
- `page_address`
- `page_to_pfn`
- `pfn_to_page`
- `vmalloc_to_page`

---

# 8. Review Questions

1. Why cannot user space read TTBR0?
2. What is ASID?
3. Why is `virt_to_phys` not valid for vmalloc?
4. What is `struct page`?
5. What is PFN?
6. What is IOVA?
7. Why is DMA address not CPU physical?
8. Who writes ARM64 translation tables?
9. Who performs ARM64 translation?
10. Why is `ioremap` not a RAM allocation?
