# Topic 05 — Page Faults and Demand Paging

## Learning Goal

Trace a page fault from ARM64 MMU exception to Linux generic MM policy,
including demand paging, copy-on-write, swap-in, file-backed faults,
stack growth, invalid access, and signal delivery.

---

# 1. What Is a Page Fault?

A page fault is an exception generated when the CPU/MMU cannot satisfy an
address access under the current translation-table state.

Reasons include:

- Page not present
- Demand-paged page
- Copy-on-write
- Swap-in
- File-backed page load
- Stack growth
- Permission violation
- Execute permission violation
- Invalid virtual address
- Alignment/access-size problem
- ARM64 translation/access flag fault

The hardware reports a fault. Linux decides policy.

---

# 2. ARM64 Hardware Fault

ARM64 MMU hardware:

1. Receives a virtual address.
2. Performs table walk.
3. Checks validity and permissions.
4. Applies memory attributes.
5. Raises an exception if translation/access fails.

The CPU reports:

- ESR: exception syndrome
- FAR: fault address
- Exception level
- Instruction/data access
- Read/write access
- Fault class

Linux architecture code reads ESR/FAR and selects the correct handler.

## Hardware Versus Software

| Question | ARM hardware | Linux software |
|---|---|---|
| Who raises fault? | ARM64 CPU/MMU | No |
| Who reports fault address? | FAR | Linux reads FAR |
| Who reports fault syndrome? | ESR | Linux decodes ESR |
| Who decides valid VMA? | Hardware does not know | Linux VMA lookup |
| Who allocates page? | Hardware does not allocate | Linux buddy allocator |
| Who loads file page? | Hardware does not load | Linux page cache/VFS |
| Who handles swap-in? | Hardware does not swap | Linux swap code |
| Who sends SIGSEGV? | Hardware does not send | Linux signal code |

---

# 3. Fault Entry

Typical ARM64 path:

```text
CPU instruction/data access
    -> ARM64 MMU
    -> translation/permission fault
    -> exception entry
    -> do_mem_abort
    -> do_page_fault
    -> user/kernel fault split
```

For user faults:

```text
do_page_fault
    -> __do_user_fault
    -> handle_mm_fault
    -> __handle_mm_fault
    -> fault-specific handler
```

For kernel faults:

```text
do_page_fault
    -> kernel fault handling
    -> panic/oops/signal/exception recovery
```

Exact function names and split points change by kernel release.

---

# 4. Linux VMA Lookup

The fault address is passed to Linux.

Linux:

1. Finds the VMA with `find_vma`/`vma_lookup`.
2. Checks VMA existence.
3. Checks permissions.
4. Determines mapping type.
5. Calls the appropriate fault handler.

If no VMA:

- Invalid access
- SIGSEGV

If VMA exists but permission fails:

- Protection violation
- SIGSEGV

If VMA is valid:

- Demand page
- Copy-on-write
- Swap-in
- File-backed load
- Stack growth

The hardware cannot perform VMA lookup.

---

# 5. Demand Paging

Demand paging means physical RAM is not allocated until first access.

Example:

```c
ptr = mmap(NULL, page_size,
           PROT_READ | PROT_WRITE,
           MAP_PRIVATE | MAP_ANONYMOUS,
           -1, 0);
```

The `mmap` creates a VMA.

On first write:

```text
CPU write virtual address
    -> ARM64 MMU page not present
    -> page fault
    -> do_anonymous_page
    -> buddy allocator
    -> zero page/new page
    -> install PTE
    -> retry instruction
```

The first write can be a minor page fault.

## Minor Fault

A minor fault does not require disk I/O.

Examples:

- First access to anonymous demand page
- Copy-on-write
- Page cache page already in RAM
- Stack growth
- Zero page

## Major Fault

A major fault requires disk/storage I/O.

Examples:

- File page absent from page cache
- Swap-in
- DAX storage access may differ

Major fault is not simply "larger fault." It means storage I/O was required.

---

# 6. Copy-on-Write

Copy-on-write, or COW, is used by `fork`.

Parent and child initially share pages.

Page-table entries are write-protected.

On child/parent write:

```text
write shared page
    -> ARM64 write permission fault
    -> do_wp_page / COW handler
    -> allocate new page
    -> copy old page
    -> install private PTE
    -> retry write
```

The hardware raises the fault. Linux performs COW policy.

---

# 7. Swap-In

When an anonymous page is swapped:

```text
page table entry -> swap entry
```

On access:

```text
CPU access
    -> ARM64 translation fault
    -> do_swap_page
    -> read swap storage
    -> allocate page
    -> install PTE
    -> retry instruction
```

This is usually a major fault because storage I/O is required.

---

# 8. File-Backed Fault

For a file-backed `mmap`:

```text
CPU access
    -> ARM64 fault
    -> find VMA
    -> file-backed fault handler
    -> page cache lookup
    -> load file page if absent
    -> install PTE
    -> retry instruction
```

If page cache already contains the page:

- Minor fault
- No disk I/O

If page cache misses:

- Major fault
- Storage I/O

---

# 9. Stack Growth

Stack is a downward-growing VMA.

When the CPU accesses a new stack page:

```text
stack access
    -> ARM64 fault
    -> VMA has VM_GROWSDOWN
    -> Linux checks growth policy
    -> expands stack VMA
    -> allocates page
    -> installs PTE
    -> retry
```

Linux enforces:

- Maximum stack size
- VMA overlap
- Security limits
- Address-space limits

ARM hardware only reports the fault address.

---

# 10. Invalid Access

Invalid access examples:

- Address has no VMA
- VMA permission is insufficient
- Write to read-only mapping
- Execute from non-executable mapping
- User access to kernel address
- Kernel access to user address without PAN/explicit access

Linux:

- Sends SIGSEGV or SIGBUS.
- May generate core dump.
- May terminate process.

ARM hardware:

- Raises permission/translation fault.
- Reports ESR/FAR.

The hardware does not decide SIGSEGV.

---

# 11. Fault Handler Functions

Typical Linux generic functions:

| Function | Role |
|---|---|
| `handle_mm_fault` | Main generic MM fault handler |
| `__handle_mm_fault` | Walk page tables and select fault |
| `do_fault` | File-backed fault |
| `do_anonymous_page` | Allocate anonymous demand page |
| `do_cow_fault` | Copy-on-write fault |
| `do_wp_page` | Write-protection fault |
| `do_swap_page` | Swap-in fault |
| `do_numa_page` | NUMA migration fault |
| `do_fault_oop` | Fault handler error |
| `vmf_insert_pfn` | Insert PFN mapping |

Typical ARM64 functions:

| Function | Role |
|---|---|
| `do_mem_abort` | Memory-abort entry |
| `do_page_fault` | Page-fault dispatch |
| `do_translation_fault` | Translation fault |
| `do_bad_area` | Invalid fault area |
| `__do_user_fault` | User fault signal |

Exact names change by kernel release.

---

# 12. Controlled User-Space Experiment

[`examples/05_page_fault.c`](../examples/05_page_fault.c) demonstrates:

- `getrusage` minor-fault counter
- Anonymous `mmap`
- First write demand fault
- `madvise(MADV_DONTNEED)`
- Second first-write fault
- `mincore`
- Fork child invalid access
- Parent waits for SIGSEGV status

The program does not intentionally crash the parent.

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    05_page_fault.c -o 05_page_fault
./05_page_fault
```

The minor-fault delta is environment-dependent. The program shows the
counter change, not a guaranteed exact value.

---

# 13. Hardware/Software Matrix

| Event | ARM hardware | Linux software |
|---|---|---|
| First anonymous write | Raises page-not-present fault | Allocates zero/new page |
| COW write | Raises permission fault | Allocates/copies page |
| Swap-in | Raises translation fault | Reads swap and installs PTE |
| File fault | Raises translation fault | Loads page cache/file |
| Stack growth | Raises fault | Expands VMA/allocates |
| Invalid access | Raises fault | Sends SIGSEGV |
| Execute violation | Raises permission fault | Sends SIGSEGV |
| Major fault | Hardware reports fault | Linux performs storage I/O |
| Minor fault | Hardware reports fault | Linux handles without storage I/O |

---

# 14. Common Misconceptions

## Page Fault Always Means Disk I/O

False. A minor fault can be resolved without storage I/O.

## Page Fault Always Means Invalid Memory

False. Demand paging and COW are valid page faults.

## ARM Hardware Decides Demand Paging

False. ARM hardware raises fault; Linux decides.

## `mmap` Allocates Physical RAM

False. The page may be allocated on first access.

## SIGSEGV Comes from the MMU

False. The MMU raises fault; Linux sends SIGSEGV.

---

# 15. Review Questions

1. What is a minor fault?
2. What is a major fault?
3. What does ESR report?
4. What does FAR report?
5. What is demand paging?
6. What is copy-on-write?
7. What is swap-in?
8. Why does a file-backed fault sometimes require disk I/O?
9. Who decides SIGSEGV?
10. Who decides VMA validity?

---

# 16. Next Topic

Topic 06 — Physical Page Frames and Buddy Allocator.

After Topic 05:

- ARM64 fault entry is clear.
- Linux VMA lookup is clear.
- Demand paging/COW/swap/file faults are clear.
- The next topic follows allocation of the physical page frame.
