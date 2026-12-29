# Topic 02 — ARM64 MMU and Address Translation

## Learning Goal

Understand how ARM64 hardware translates virtual addresses, how Linux writes
and invalidates translation tables, and which MMU values are inaccessible to
normal user space.

---

# 1. The ARM64 MMU Is Hardware

The ARM64 MMU performs actual virtual-to-physical translation for CPU
instruction and data accesses.

Linux software:

- Creates virtual address spaces.
- Writes translation-table entries.
- Sets permissions and memory attributes.
- Configures ASID and TTBR use.
- Invalidates TLB entries after changes.
- Handles faults reported by the CPU/MMU.

ARM64 hardware:

- Reads translation tables.
- Performs table walks.
- Checks permissions.
- Applies memory attributes.
- Uses TLB entries.
- Raises translation/permission faults.
- Reports fault syndrome/address through ESR/FAR.

The MMU is not a Linux policy engine. Linux decides mappings; ARM64 hardware
enforces them.

---

# 2. Virtual Address Classes

ARM64 has different address ranges for user and kernel.

## TTBR0

TTBR0 normally maps lower user-space virtual addresses.

Linux:

- Uses TTBR0 for user address spaces.
- Switches TTBR0 when switching processes.
- Uses ASID to distinguish user address spaces.

## TTBR1

TTBR1 normally maps upper kernel-space virtual addresses.

Linux:

- Uses TTBR1 for kernel virtual mappings.
- Shares kernel mappings across processes.
- Uses kernel-specific translation-table entries.

The exact kernel configuration may change address-space layout and TTBR use.

## ASID

ASID identifies a user address space.

ARM hardware uses ASID with TLB entries. The same virtual address in two
processes can have different translations without flushing every TLB entry.

Linux:

- Assigns ASIDs.
- Reuses ASIDs carefully.
- Flushes TLB entries when ASID reuse occurs.

ASID is hardware state. Normal user space cannot read it.

---

# 3. Translation Table Walk

ARM64 translation uses a table hierarchy.

Typical 4K granule layout:

```text
virtual address
    -> PGD index
    -> P4D index (if 5-level)
    -> PUD index
    -> PMD index
    -> PTE index
    -> physical page frame
```

For 4-level paging, the hierarchy is:

```text
PGD -> PUD -> PMD -> PTE
```

For 5-level paging:

```text
PGD -> P4D -> PUD -> PMD -> PTE
```

The hardware table walker uses the virtual address indexes and table base
register. Linux generic MM uses the same hierarchy abstractions.

## Block Entry

A block entry can map a large range:

- PUD block
- PMD block
- Contiguous PTE entries

This reduces table walks and TLB pressure.

## Page Entry

A PTE maps one page. The PTE contains:

- Physical page frame
- Permissions
- Memory attributes
- Valid/present state
- Access/dirty information
- Architecture-specific flags

---

# 4. Page Granule

ARM64 supports page granules:

- 4K
- 16K
- 64K

The kernel configuration chooses the granule.

The granule affects:

- Page size
- Table index widths
- Table depth
- Huge-page sizes
- TLB coverage
- Memory footprint
- DMA alignment
- Kernel/user address layout

Linux software:

- Configures page-table types for the selected granule.
- Uses architecture helpers.
- Chooses page-table depth.
- Applies granule-specific mapping rules.

ARM hardware:

- Walks the selected table format.
- Uses the selected granule.
- Uses TLB entries for the resulting mappings.

---

# 5. TLB

The translation lookaside buffer caches virtual-to-physical translations.

TLB hit:

```text
virtual address -> TLB -> physical address
```

TLB miss:

```text
virtual address -> table walk -> PTE/block -> physical address
```

The TLB is hardware cache state. Linux does not manually inspect it.

Linux invalidates TLB entries when:

- A mapping changes.
- A page-table entry changes.
- A process switches.
- An ASID is reused.
- A page is unmapped.
- Permission changes.
- A mapping is removed.

Incorrect TLB invalidation can leave stale translations.

## ARM64 TLB Operations

ARM64 uses TLBI instructions/operations such as:

- `TLBI VMALLE1`
- `TLBI VAE1`
- `TLBI VAE1IS`
- ASID-specific invalidation
- Last-level invalidation

Kernel code uses architecture helpers rather than direct assembly in generic
MM.

---

# 6. Fault Types

ARM64 MMU faults include:

- Translation fault
- Access flag fault
- Permission fault
- Alignment fault
- Address-size fault
- Synchronous external abort
- Instruction/data access fault

The CPU reports:

- ESR: exception syndrome
- FAR: fault address
- EL: exception level
- Instruction/data information
- Read/write information

Linux architecture fault code:

1. Receives the exception.
2. Reads ESR/FAR.
3. Determines fault class.
4. Selects user/kernel fault handling.
5. Calls generic MM for user faults.
6. Sends signal or handles kernel fault.

Hardware reports the fault. Linux decides the policy.

---

# 7. EL0/EL1 and Privilege

ARM64 exception levels:

| Level | Typical use |
|---|---|
| EL0 | User applications |
| EL1 | Linux kernel |
| EL2 | Hypervisor |
| EL3 | Secure monitor |

EL0 user code:

- Uses TTBR0 user mappings.
- Cannot access kernel mappings normally.
- Has reduced privilege.

EL1 kernel:

- Uses kernel mappings.
- Handles user faults.
- Uses privileged MMU operations.
- Configures TTBR0/TTBR1 and ASID.

EL2/EL3 may provide virtualization and secure-world behavior. Linux MM
policy can be affected by hypervisor and secure-monitor configuration.

---

# 8. Linux Architecture Code

Typical ARM64 source locations:

| Source | Role |
|---|---|
| `arch/arm64/mm/fault.c` | Fault handling |
| `arch/arm64/mm/mmu.c` | MMU setup/mapping |
| `arch/arm64/mm/proc.S` | CPU MMU switch helpers |
| `arch/arm64/kernel/head.S` | Early kernel MMU setup |
| `arch/arm64/include/asm/pgtable.h` | Page-table helpers |
| `arch/arm64/include/asm/tlbflush.h` | TLB invalidation helpers |
| `arch/arm64/include/asm/memory.h` | Address-space layout |
| `arch/arm64/include/asm/pgtable-prot.h` | Page permissions/attributes |

Typical functions:

- `do_page_fault`
- `do_mem_abort`
- `do_translation_fault`
- `do_bad_area`
- `__do_user_fault`
- `cpu_switch_mm`
- `__cpu_do_switch_mm`
- `__flush_tlb_*`
- `__tlbi`
- `paging_init`
- `map_mem`
- `create_pgd_mapping`
- `__create_page_tables`
- `__enable_mmu`

Exact names change by kernel release.

---

# 9. What User Space Cannot Read

Normal user space cannot directly read:

- TTBR0_EL1
- TTBR1_EL1
- ASID
- TLB contents
- Page-table walk state
- ESR/FAR for kernel faults
- MMU configuration registers
- Translation-table base directly

User space can observe:

- Virtual addresses
- `/proc/self/maps`
- `/proc/self/pagemap`
- Page size
- CPU architecture
- CPU feature strings
- Fault behavior through signals

The diagnostic example prints virtual addresses and pagemap PFN. It cannot
prove TTBR0/ASID/TLB state.

---

# 10. ARM64 Diagnostic Example

[`examples/02_arm64_translation_trace.c`](../examples/02_arm64_translation_trace.c)
demonstrates:

- Architecture detection with `uname`
- Page-size detection
- Anonymous `mmap`
- Virtual address print
- Virtual page index
- Page offset
- `/proc/self/pagemap` PFN read
- `/proc/self/maps` mapping lookup
- `/proc/cpuinfo` feature display

The program is portable. On x86 it prints that ARM64-specific MMU state
cannot be inspected. On ARM64 it prints the current architecture and page
size.

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    02_arm64_translation_trace.c -o 02_arm64_translation_trace
./02_arm64_translation_trace
```

The program cannot read TTBR0, TTBR1, ASID, or TLB. Those values require
privileged architecture code or a kernel module.

---

# 11. Hardware/Software Matrix

| Question | ARM hardware answer | Linux software answer |
|---|---|---|
| Who performs translation? | ARM64 MMU | Linux writes tables |
| Who selects TTBR0/TTBR1? | MMU uses registers | Linux configures/registers |
| Who chooses ASID? | MMU uses ASID | Linux allocates/reuses ASID |
| Who caches translation? | TLB hardware | Linux invalidates TLB |
| Who raises fault? | ARM64 CPU/MMU | Linux fault handler |
| Who decides VMA policy? | Hardware does not decide | Linux VMA policy |
| Who decides page granule? | Hardware supports configured granule | Kernel configuration chooses granule |
| Who decides 4/5-level paging? | Hardware supports configured mode | Kernel configuration chooses mode |
| Who decides permission bits? | MMU enforces | Linux sets PTE permissions |
| Who decides page allocation? | Hardware does not decide | Linux buddy allocator |

---

# 12. Common Misconceptions

## TTBR0 Is a Physical Address

TTBR0 contains a translation-table base address. It is architecture-specific
register state, not a user virtual address.

## ASID Is a Process ID

ASID is a hardware address-space identifier. It is not the Linux PID.

## TLB Is a Linux Cache

The TLB is ARM hardware cache state. Linux invalidates it.

## A Page Fault Means RAM Is Missing

A page fault can mean:

- Demand paging
- Copy-on-write
- Permission violation
- Stack growth
- Swap-in
- Invalid access
- File-backed mapping

## User Space Can Read TTBR0

Normal user space cannot read EL1 system registers.

---

# 13. Review Questions

1. What is the difference between TTBR0 and TTBR1?
2. What is ASID?
3. Why does Linux invalidate TLB entries?
4. What is the difference between 4K/16K/64K granules?
5. What is a block entry?
6. What does ESR report?
7. What does FAR report?
8. Why cannot user space read TTBR0?
9. Who performs translation: ARM hardware or Linux?
10. Who decides page fault policy: ARM hardware or Linux?

---

# 14. Next Topic

Topic 03 — Page-Table Formats and Linux Page-Table Helpers.

After Topic 02:

- ARM64 MMU hardware role is clear.
- TTBR0/TTBR1/ASID/TLB concepts are established.
- Fault syndrome/address concepts are established.
- The next topic maps Linux PGD/P4D/PUD/PMD/PTE helpers to ARM64 entries.
