# Topic 04 — Process Address Spaces and VMAs

## Learning Goal

Understand how Linux represents a process address space with `mm_struct`,
how contiguous policy regions are represented by `vm_area_struct`, and how
ARM64 TTBR0/ASID provides hardware isolation.

---

# 1. Process Address Space

A process address space is a Linux virtual-memory policy object.

Linux uses:

- `mm_struct` for the whole address space
- `vm_area_struct` for contiguous policy regions
- Page tables for hardware mappings
- VMA flags for mapping policy
- Page faults for demand-paging behavior

The hardware MMU does not know about VMAs. ARM64 hardware sees:

- A virtual address
- TTBR0/TTBR1 table base
- ASID
- PTE permissions/attributes

Linux software decides:

- Which VMA owns an address
- Whether a mapping is anonymous or file-backed
- Whether a fault is valid
- Whether to allocate, load, COW, or signal

---

# 2. `mm_struct`

`mm_struct` represents a process address space.

Typical fields include:

- Page-table root/PGD
- VMA list/tree/map
- Start/end address fields
- Heap start/brk
- Stack start
- Mapping count
- RSS/accounting
- Memory policy
- Context/ASID-related state
- User/owner information

The exact fields change by kernel release.

`mm_struct` is Linux software metadata. It is not an ARM hardware register.

## Thread Sharing

Threads in the same process share:

- `mm_struct`
- Address space
- Page tables
- VMAs
- Heap
- Mappings

Threads have separate:

- Task structures
- Kernel stacks
- Registers
- User stack state

ARM64 ASID identifies the address-space context. Linux PID/TID is not ASID.

---

# 3. `vm_area_struct`

A VMA describes a contiguous virtual range with a common policy.

Examples:

- Code mapping
- Read-only data
- Heap
- Stack
- Anonymous `mmap`
- File-backed `mmap`
- Shared memory
- Guard page

VMA fields include:

- Start/end virtual address
- VMA flags
- File and file offset
- VM operations
- Access permissions
- Shared/private policy
- Anonymous/file-backed state
- NUMA policy
- Memory cgroup charge context

The exact fields change by kernel release.

## VMA Flags

Typical flags:

| Flag | Meaning |
|---|---|
| `VM_READ` | Read allowed |
| `VM_WRITE` | Write allowed |
| `VM_EXEC` | Execute allowed |
| `VM_SHARED` | Shared mapping |
| `VM_MAYREAD` | Read permission may be set |
| `VM_MAYWRITE` | Write permission may be set |
| `VM_MAYEXEC` | Execute permission may be set |
| `VM_GROWSDOWN` | Stack-like downward growth |
| `VM_ACCOUNT` | Accounting |
| `VM_IO` | Device I/O mapping |
| `VM_DONTEXPAND` | Prevent expansion |

VMA flags are Linux policy. ARM64 PTE permissions are hardware enforcement.

---

# 4. Address-Space Layout

Typical user-space layout:

```text
high addresses
    kernel-space mappings
    stack
    mmap region
    heap/brk
    BSS/data/text
low addresses
```

The exact layout depends on:

- Architecture
- Kernel configuration
- ASLR
- PIE
- 4K/16K/64K granule
- VA bits
- 4/5-level paging
- Kernel version
- Distribution configuration

ARM64 user addresses normally use TTBR0. Kernel addresses normally use TTBR1.

The Linux software layout is not the same as ARM hardware physical memory.

---

# 5. `mmap`

`mmap` creates a virtual mapping.

It does not necessarily allocate physical RAM immediately.

Example:

```c
ptr = mmap(NULL, page_size,
           PROT_READ | PROT_WRITE,
           MAP_PRIVATE | MAP_ANONYMOUS,
           -1, 0);
```

This creates:

- A VMA
- A virtual range
- Linux mapping policy
- A demand-paging possibility

On first write:

- ARM64 CPU accesses virtual address.
- MMU faults if page not present.
- Linux page-fault handler allocates a page.
- Linux installs PTE.
- CPU retries the instruction.

## File-Backed `mmap`

```c
ptr = mmap(NULL, length,
           PROT_READ,
           MAP_PRIVATE,
           fd, 0);
```

This creates a file-backed VMA.

On fault:

- Linux finds file page.
- Linux loads page from page cache/storage.
- Linux installs PTE.
- CPU retries.

---

# 6. `brk`

`brk` changes the program break.

The heap grows/shrinks:

```text
old brk
    -> new brk
```

`malloc` commonly uses:

- `brk` for smaller heap allocations
- `mmap` for larger allocations
- Allocator policy

Linux `do_brk_flags` handles brk policy. The exact allocator behavior depends
on libc.

`brk` is a user-space interface. Linux software implements the mapping.

---

# 7. VMA Lookup

When a fault occurs, Linux finds the VMA for the fault address.

Typical flow:

```text
fault address
    -> find_vma / vma_lookup
    -> VMA found?
    -> permission check
    -> mapping type
    -> anonymous/file-backed/swap
    -> fault handler
```

The ARM MMU reports the fault address. Linux VMA lookup decides whether the
address belongs to a valid mapping.

If no VMA:

- Invalid access
- Signal such as SIGSEGV

If VMA exists but permissions fail:

- Protection violation
- Signal such as SIGSEGV

If VMA is valid:

- Demand page
- COW
- Swap-in
- File page load
- Stack growth

---

# 8. VMA Merge and Split

Linux may merge adjacent VMAs with compatible policy.

Linux may split a VMA when:

- `mprotect` changes only part of a range
- `munmap` removes part
- `mmap` overlaps a range
- A mapping is replaced

The VMA tree/map is Linux software. ARM page tables are hardware mappings.

VMA policy and PTE mapping must remain consistent.

---

# 9. ARM64 TTBR0/ASID

ARM64 hardware:

- TTBR0 maps user virtual addresses.
- ASID identifies user address-space context.
- TLB caches translations.

Linux:

- Switches user MMU context.
- Assigns/reuses ASID.
- Changes TTBR0 table base.
- Invalidates TLB entries.
- Creates user page tables.

The Linux PID is not ASID.

Threads in one process share address space and ASID context. Separate processes
have separate address spaces and ASID context.

---

# 10. Kernel Address Space

Kernel mappings normally use TTBR1.

Kernel address-space layout includes:

- Direct-map RAM
- VMALLOC
- Module mappings
- Kernel text/data
- I/O mappings
- Fixmap
- PCI/MMIO mappings
- KASAN shadow
- KASLR randomized regions

The exact layout changes by kernel configuration.

Linux kernel code uses kernel virtual addresses. ARM64 MMU translates them
through TTBR1 mappings.

---

# 11. User-Space Diagnostic Example

[`examples/04_vma_map.c`](../examples/04_vma_map.c) demonstrates:

- `/proc/self/maps` parsing
- Anonymous `mmap`
- File-backed `mmap`
- `mprotect`
- VMA permission changes
- `munmap`
- `malloc`/heap observation
- Address ordering

The program cannot create kernel `vm_area_struct` objects. It observes Linux
VMA policy through `/proc/self/maps`.

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    04_vma_map.c -o 04_vma_map
./04_vma_map
```

The output varies by libc, ASLR, kernel, and architecture.

---

# 12. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| User virtual address | MMU translates | Linux VMA policy |
| TTBR0 | MMU uses | Linux configures |
| ASID | MMU uses | Linux assigns/reuses |
| VMA | Hardware does not know | Linux `vm_area_struct` |
| `mmap` | Hardware does not decide | Linux creates VMA/mapping |
| `brk` | Hardware does not decide | Linux changes heap mapping |
| Fault address | MMU reports | Linux VMA lookup |
| Permission | MMU enforces | Linux VMA/PTE policy |
| File-backed mapping | Hardware does not know | Linux page-cache/file fault |
| Stack growth | Hardware raises fault | Linux VMA growth policy |

---

# 13. Common Misconceptions

## VMA Is a Page Table

False. VMA is Linux policy metadata. Page tables are hardware mappings.

## `mmap` Allocates Physical RAM

False. `mmap` creates virtual mapping policy. Physical allocation may occur on
first access.

## ASID Is PID

False. ASID is hardware address-space identifier.

## Threads Have Separate Address Spaces

False. Threads in one process share `mm_struct` and VMAs.

## Kernel Address Space Uses TTBR0

Normally false. Kernel mappings use TTBR1 on ARM64 Linux.

---

# 14. Review Questions

1. What is `mm_struct`?
2. What is `vm_area_struct`?
3. Why does `mmap` not necessarily allocate physical RAM?
4. What is the difference between VMA policy and PTE mapping?
5. What does `find_vma` do?
6. Why can a fault address belong to no VMA?
7. Why does `mprotect` split a VMA?
8. What is the relationship between ASID and PID?
9. What is TTBR0?
10. What is TTBR1?

---

# 15. Next Topic

Topic 05 — Page Faults and Demand Paging.

After Topic 04:

- Process address spaces and VMAs are clear.
- `mmap`/`brk` policy is clear.
- ARM64 TTBR0/ASID relationship is clear.
- The next topic traces a real page fault from CPU/MMU to Linux handler.
