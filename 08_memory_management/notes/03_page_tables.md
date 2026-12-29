# Topic 03 — Page-Table Formats and Linux Page-Table Helpers

## Learning Goal

Understand Linux's page-table hierarchy and helpers, and map them to ARM64
hardware page-table entries.

This topic connects:

- Linux generic page-table abstractions
- ARM64 translation-table entry format
- 4-level/5-level paging
- 4K/16K/64K page granules
- PTE permissions and attributes
- Block mappings and contiguous entries

---

# 1. Linux Page-Table Hierarchy

Linux uses page-table abstraction levels:

```text
PGD -> P4D -> PUD -> PMD -> PTE
```

For 4-level paging:

```text
PGD -> PUD -> PMD -> PTE
```

For 5-level paging:

```text
PGD -> P4D -> PUD -> PMD -> PTE
```

P4D is a compile-time abstraction. On configurations without 5-level paging,
P4D may be folded into PGD.

## Linux Generic Helpers

Typical helpers:

| Helper | Purpose |
|---|---|
| `pgd_offset` | Find PGD entry for virtual address |
| `p4d_offset` | Find P4D entry |
| `pud_offset` | Find PUD entry |
| `pmd_offset` | Find PMD entry |
| `pte_offset_map` | Find/map PTE entry |
| `pte_present` | Test present/valid state |
| `pte_dirty` | Test dirty state |
| `pte_accessed` | Test access state |
| `set_pte` | Write PTE |
| `ptep_set_access_flags` | Update access/dirty flags |
| `ptep_get` | Read PTE |

Generic MM calls these helpers. Architecture code implements the
architecture-specific behavior.

---

# 2. ARM64 Translation Tables

ARM64 hardware reads translation-table entries.

The entry format contains:

- Valid bit
- Table/block/page descriptor type
- Output address/PFN
- Access permissions
- Memory attributes
- Shareability
- Access flag
- Dirty state where applicable
- UXN/PXN execute-never controls
- Contiguous mapping flag
- Architecture-specific software bits

Linux sets these bits through ARM64 page-table helpers.

## PTE Versus `struct page`

A PTE is a hardware translation-table entry.

`struct page` is Linux software metadata for a physical page frame.

They are different:

| Object | Role |
|---|---|
| PTE | Virtual-to-physical hardware mapping |
| `struct page` | Linux metadata for physical page frame |
| VMAs | Linux policy for virtual ranges |
| PFN | Physical page-frame number |

---

# 3. Page-Table Entry Levels

## PGD

PGD is the top-level page directory.

Linux:

- Uses `mm->pgd` for process page tables.
- Selects a PGD for process switching.
- Creates kernel mappings in kernel PGD.

ARM hardware:

- Uses TTBR0/TTBR1 table base.
- Walks the top-level table.

## P4D

P4D exists for 5-level paging.

On 4-level configurations, P4D is folded.

## PUD

PUD is the third/fourth level depending on 4/5-level.

It can contain:

- A PUD table pointer
- A block mapping

## PMD

PMD is the lower table level.

It can contain:

- A PMD table pointer
- A block mapping
- A transparent huge-page entry

## PTE

PTE maps one page.

It contains:

- PFN/output address
- Permissions
- Memory attributes
- Valid/access flags
- Execute-never controls

---

# 4. Block Mappings

A block mapping maps a large range with one entry.

ARM64 block entries can appear at:

- PUD level
- PMD level

Linux uses block mappings for:

- Kernel direct mappings
- Large static mappings
- Huge pages
- Contiguous memory mappings

Block mappings reduce:

- Table walks
- Table memory
- TLB pressure

They can increase:

- Alignment requirements
- Mapping granularity restrictions
- Splitting cost

---

# 5. Contiguous PTE Entries

ARM64 supports contiguous translation-table entries.

Contiguous entries:

- Cover a larger range with a set of entries.
- Use a single TLB entry in some configurations.
- Reduce TLB pressure.
- Require alignment and contiguous physical mappings.

Linux architecture code may create contiguous PTE mappings for:

- Huge pages
- Kernel mappings
- Large device mappings

Contiguous entries are hardware behavior. Linux decides when to use them.

---

# 6. 4K/16K/64K Granules

The selected page granule changes table index widths.

| Granule | Page size | Typical effects |
|---|---:|---|
| 4K | 4096 bytes | Common Linux default, fine-grained mappings |
| 16K | 16384 bytes | Fewer table levels/entries for same range |
| 64K | 65536 bytes | Larger pages, fewer TLB entries |

Linux kernel configuration selects the granule.

ARM hardware:

- Uses the configured granule.
- Walks the selected table format.
- Uses the selected block/page sizes.

Linux software:

- Uses granule-specific page-table helpers.
- Applies granule-specific huge-page rules.
- Uses architecture constants.

---

# 7. 4-Level and 5-Level Paging

## 4-Level

```text
PGD -> PUD -> PMD -> PTE
```

## 5-Level

```text
PGD -> P4D -> PUD -> PMD -> PTE
```

Linux generic MM uses P4D abstraction. On 4-level configurations P4D is folded.

ARM64 hardware supports configured VA bits and translation-table depth.
Linux kernel configuration determines whether 5-level paging is used.

The virtual address width and kernel configuration determine:

- Maximum virtual address
- Table depth
- Address-space layout
- TTBR0/TTBR1 ranges

---

# 8. ARM64 PTE Permission/Attribute Fields

Typical ARM64 PTE fields:

| Field | Meaning |
|---|---|
| Valid | Entry is valid |
| AF | Access flag |
| AP | Access permission |
| SH | Shareability |
| AttrIdx | Memory attribute index |
| UXN | User execute-never |
| PXN | Privileged execute-never |
| Contiguous | Contiguous-entry hint |
| Output address | PFN/physical page |

Linux page-table helpers translate generic Linux flags into ARM64 bits.

Examples:

- Read-only mapping
- Read/write mapping
- User mapping
- Kernel mapping
- Execute mapping
- Non-executable mapping
- Device memory
- Normal cacheable memory

---

# 9. Linux Helper Trace

Example virtual address lookup:

```text
pgd_offset(mm, address)
    -> pgd
p4d_offset(pgd, address)
    -> p4d
pud_offset(p4d, address)
    -> pud
pmd_offset(pud, address)
    -> pmd
pte_offset_map(pmd, address)
    -> pte
```

The generic MM code calls these helpers.

Architecture code implements:

- Index extraction
- Entry type
- PTE read/write
- Permission conversion
- Access flag handling
- Dirty handling
- Contiguous-entry behavior

---

# 10. Hardware/Software Boundary

| Item | ARM hardware | Linux software |
|---|---|---|
| Table walk | Performs | Linux writes entries |
| PTE valid bit | Enforces | Linux sets/clears |
| Permissions | Enforces | Linux chooses |
| Memory attributes | Applies | Linux sets AttrIdx |
| Block entry | Uses | Linux creates/removes |
| Contiguous PTE | Uses | Linux decides mapping |
| Access flag | Hardware sets/uses | Linux reads/clears |
| Dirty flag | Hardware/software dependent | Linux manages |
| TLB | Caches | Linux invalidates |
| PFN | Hardware output address | Linux allocates page |

---

# 11. User-Space Diagnostic Example

[`examples/03_page_table_flags.c`](../examples/03_page_table_flags.c)
demonstrates:

- Anonymous `mmap`
- `mprotect(PROT_READ)`
- `mprotect(PROT_READ | PROT_WRITE)`
- `/proc/self/maps` permission parsing
- `/proc/self/pagemap` present/swap/PFN read
- Virtual address and page offset
- PTE/permission limitation explanation

The program cannot read the actual PTE. Normal user space cannot read:

- PGD/PUD/PMD/PTE entries
- ARM64 PTE permission bits
- TTBR0 table base
- ASID
- TLB contents

The program observes:

- Linux VMA permissions through `/proc/self/maps`
- Pagemap present/swap/PFN state
- Changes after `mprotect`

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    03_page_table_flags.c -o 03_page_table_flags
./03_page_table_flags
```

The output is diagnostic. Pagemap PFN 0 in WSL may be virtualization
exposure, not a valid physical address.

---

# 12. Common Misconceptions

## PTE Is `struct page`

False. PTE is a hardware mapping entry. `struct page` is Linux metadata.

## P4D Always Exists

False. P4D may be folded on 4-level configurations.

## A PTE Always Maps One Page

False. PUD/PMD block entries and contiguous PTE entries can map larger ranges.

## Linux Generic MM Directly Writes ARM64 PTE Bits

False. Generic MM calls architecture helpers. ARM64 code writes entry bits.

## User Space Can Read PTE

False. Normal user space cannot read page-table entries directly.

---

# 13. Review Questions

1. What is the difference between PGD/P4D/PUD/PMD/PTE?
2. When is P4D folded?
3. What is a block entry?
4. What is a contiguous PTE?
5. What changes with 4K/16K/64K granules?
6. What is the difference between PTE and `struct page`?
7. Which ARM64 PTE fields control permissions?
8. Which ARM64 fields control execute-never?
9. Who performs table walking?
10. Who decides block-mapping policy?

---

# 14. Next Topic

Topic 04 — Process Address Spaces and VMAs.

After Topic 03:

- Linux page-table hierarchy is clear.
- ARM64 PTE/block/contiguous concepts are clear.
- Hardware/software responsibilities are clear.
- The next topic applies the hierarchy to process address spaces and VMAs.
