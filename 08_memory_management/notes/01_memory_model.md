# Topic 01 — Memory Mental Model and Address Types

## Learning Goal

Build a precise vocabulary for virtual addresses, physical addresses, page
frames, DMA addresses, I/O addresses, device memory, and cacheable memory.

This topic is the foundation for every later memory-management topic.

---

# 1. The Central Question

When a CPU instruction executes:

```text
mov x0, [x1]
```

the value in `x1` is a **virtual address** from the CPU's point of view.

The ARM64 MMU may translate it to a **physical address**. The memory
controller then accesses DRAM at that physical address.

The Linux kernel controls the translation tables and virtual-memory policy,
but the ARM64 MMU performs the actual translation.

This is the core hardware/software split:

```text
CPU virtual address
    -> ARM64 MMU hardware
    -> physical address
    -> DRAM controller
    -> RAM

Linux software
    -> creates virtual address spaces
    -> writes translation tables
    -> assigns VMAs
    -> decides allocation/reclaim policy
```

---

# 2. Address Types

## Virtual Address

A virtual address is the address seen by CPU instructions.

Examples:

- A user process `0x555555555000`
- A kernel virtual address `0xffff...`
- An address returned by `mmap`
- An address returned by `malloc`

The same virtual address in two processes can refer to different physical
pages. This is the purpose of per-process address spaces and TTBR0 ASIDs.

## Physical Address

A physical address identifies a location in the system's physical address
space.

Examples:

- DRAM address
- MMIO register address
- I/O device address
- Reserved firmware region

The CPU MMU translates virtual addresses to physical addresses. Some
kernel mappings may use direct physical-to-virtual mappings.

## Kernel Virtual Address

A kernel virtual address is used by kernel code.

It may map:

- DRAM
- Device MMIO registers
- VMALLOC ranges
- DMA-coherent memory
- Direct-map pages
- Kernel modules

The exact layout varies by kernel configuration and architecture.

## User Virtual Address

A user virtual address belongs to a process address space.

Linux represents the process address space with `mm_struct`. Contiguous
policy regions are represented by `vm_area_struct`.

## Page Frame Number

A page frame number, or PFN, identifies a physical page frame.

```text
physical_address = PFN * PAGE_SIZE + offset
```

The Linux `struct page` is a software object describing a physical page frame.

## Page and Page Frame

The words page and page frame are related but not identical:

| Term | Meaning |
|---|---|
| Page | A virtual-memory unit or mapping unit |
| Page frame | A physical-memory page-sized unit |
| `struct page` | Linux software metadata for a physical page frame |
| PTE | Hardware translation-table entry for one virtual page |

A virtual page can map to a physical page frame.

## DMA Address

A DMA address is the address used by a DMA-capable device.

It is not always a CPU physical address:

- A device may use a bus address.
- An IOMMU/SMMU may translate a device virtual address to physical RAM.
- A DMA address may be an IOVA.
- A DMA engine may have address-width limits.

Linux DMA APIs abstract these differences.

## IOVA

IOVA means I/O virtual address.

An SMMU/IOMMU can translate:

```text
device DMA address / IOVA
    -> SMMU/IOMMU translation
    -> CPU physical address
```

The device sees the IOVA. The CPU/DRAM sees the physical address.

## I/O Address / MMIO Address

An I/O address or MMIO address identifies device registers.

The CPU accesses device registers through memory-mapped I/O:

```text
kernel virtual address
    -> MMU
    -> device MMIO physical address
    -> device register
```

Linux normally maps device registers with `ioremap`.

## Device Memory

Device memory is memory with device-specific attributes:

- Registers
- FIFO
- GPU/device memory
- PCI BAR
- SoC peripheral memory

ARM64 normally maps device registers with Device memory attributes. Device
memory is not ordinary cacheable RAM.

---

# 3. Hardware/Software Boundary

## ARM Hardware

ARM64 hardware performs:

- Virtual-to-physical translation
- Page-table walking
- Permission checks
- TLB lookup
- Cache lookup
- Memory attribute enforcement
- Access fault generation
- Device memory behavior
- DMA device address translation through SMMU/IOMMU

ARM hardware does not decide:

- Which user VMA owns an address
- Whether a page should be demand-paged
- Which physical page is allocated
- Which page should be reclaimed
- Which process is OOM-killed
- Which page should be shared through KSM

## Linux Software

Linux decides:

- Address-space layout
- VMA policy
- Page-table entries
- Page allocation
- Demand-paging policy
- Reclaim policy
- Swap policy
- DMA mapping policy
- Memory cgroup policy
- OOM victim policy

Linux architecture code programs ARM hardware:

- Writes translation-table entries
- Configures TTBR0/TTBR1
- Configures ASID
- Flushes TLB entries
- Handles ARM fault syndrome
- Sets memory attributes
- Programs SMMU/IOMMU where applicable

---

# 4. ARM64 Address-Translation Insight

ARM64 CPU instruction/data accesses use virtual addresses.

The MMU:

1. Uses TTBR0 or TTBR1.
2. Uses the ASID and virtual address.
3. Walks translation tables.
4. Finds a PTE or block entry.
5. Checks permissions and memory attributes.
6. Produces a physical address.
7. Uses the TLB to cache the result.

Linux:

1. Creates a user or kernel address space.
2. Creates page-table entries.
3. Sets permissions and memory attributes.
4. Flushes TLB entries after changes.
5. Handles faults when hardware cannot translate or permission fails.

This is why Linux page tables are both:

- Software data structures controlled by Linux
- Hardware translation-table formats understood by ARM64 MMU

---

# 5. Virtual Address to Physical Address

Example:

```text
virtual address = 0x0000_5555_5555_5000
page size       = 4096
page offset     = 0x000
virtual page    = 0x0000_5555_5555_5
```

The MMU looks up the virtual page. A PTE gives a PFN:

```text
PFN = 12345
physical address = (12345 * 4096) + 0x000
```

Linux may use `/proc/<pid>/pagemap` to expose the PFN, but pagemap is a
diagnostic interface and has permission restrictions.

The example program uses `/proc/self/pagemap` for the current process.

---

# 6. Cacheable and Non-Cacheable Memory

ARM memory attributes determine cache behavior:

| Attribute | Use |
|---|---|
| Normal cacheable | Ordinary RAM |
| Normal non-cacheable | RAM with cache disabled |
| Device-nGnRnE | Strict device register behavior |
| Device-nGnRE | Device with limited reordering |
| Write-Back | Cacheable write-back memory |
| Write-Through | Cacheable write-through memory |

Linux maps ordinary RAM with Normal cacheable attributes. Device registers
are mapped with Device attributes. DMA coherency depends on hardware and
Linux DMA API policy.

The CPU cache is hardware. Linux software selects memory attributes and
performs cache maintenance when required.

---

# 7. User-Space Example

[`examples/01_address_types.c`](../examples/01_address_types.c) demonstrates:

- `getpagesize`
- `mmap` anonymous memory
- Virtual address printing
- Page offset calculation
- `/proc/self/maps` lookup
- `/proc/self/pagemap` PFN lookup
- Physical address calculation
- `munmap`

The example does not show DMA or I/O addresses because normal user space
cannot safely access hardware DMA mappings or device registers.

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    01_address_types.c -o 01_address_types
./01_address_types
```

The program may show a PFN of zero if the page is not resident or pagemap
permission prevents reading. That is a normal diagnostic limitation.

---

# 8. Common Misconceptions

## Virtual Address Is a Physical Address

False. A virtual address is translated through the MMU.

## `malloc()` Returns a Physical Address

False. `malloc()` returns a virtual address.

## DMA Address Is Always CPU Physical Address

False. DMA addresses may be IOVA or bus addresses.

## `mmap()` Always Allocates Physical RAM

False. `mmap` creates virtual mappings. Physical pages may be allocated on
first access through demand paging.

## `ioremap()` Is an Allocation API

False. `ioremap` maps device physical addresses into kernel virtual address
space. It does not allocate ordinary RAM.

## `struct page` Is the Page Table

False. `struct page` describes physical page-frame metadata. Page tables
describe virtual-to-physical mappings.

---

# 9. Review Questions

1. What is the difference between virtual and physical address?
2. Why can two processes use the same virtual address?
3. What is a PFN?
4. Why is a DMA address not always a CPU physical address?
5. What is IOVA?
6. Why is device MMIO not ordinary cacheable RAM?
7. What does ARM64 MMU hardware do?
8. What does Linux software decide?
9. Why does `mmap` not necessarily allocate physical RAM immediately?
10. Why is `struct page` not a page-table entry?

---

# 10. Next Topic

Topic 02 — ARM64 MMU and Address Translation.

After Topic 01:

- Virtual/physical/DMA/IOVA vocabulary is established.
- Hardware/software responsibility is clear.
- ARM64 MMU role is understood.
- The next topic will trace TTBR0/TTBR1, ASID, TLB, and translation faults.
