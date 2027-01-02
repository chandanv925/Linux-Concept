# **Chapter 09 — Linux Page Fault Handling: From CPU Exception to Kernel Resolution**

In Chapter 08, we learned how Linux uses virtual addresses, page tables, VMAs and the ARM64 MMU.

Now we will study what happens when the CPU cannot complete a memory access because the required translation or permission is missing.

This is called a **page fault**.

For a Linux kernel/BSP engineer, this chapter is particularly important because page faults connect three things:

1. **CPU hardware:** ARM64 MMU and exception mechanism.
2. **Linux kernel:** exception handlers and memory-management subsystem.
3. **Physical memory:** page allocation, page tables and actual RAM.

We will trace the entire journey:

```plaintext
Application executes memory access
              |
              v
          ARM64 CPU
              |
              v
             MMU
              |
              v
       Translation fault
              |
              v
     ARM64 exception entry
              |
              v
       Linux exception handler
              |
              v
       Page-fault handling
              |
              v
       Find VMA and permissions
              |
              v
       Allocate/find physical page
              |
              v
       Update page-table entry
              |
              v
       Return from exception
              |
              v
       Retry original instruction
```

## **Chapter roadmap**

1. What exactly is a page fault?
2. Why does the CPU generate a page fault?
3. ARM64 exception levels and synchronous exceptions.
4. Important ARM64 exception registers.
5. Translation fault versus permission fault.
6. ARM64 exception entry into Linux.
7. Linux page-fault handling functions.
8. `handle_mm_fault()` and the generic MM subsystem.
9. Anonymous page faults.
10. File-backed page faults.
11. Copy-on-Write page faults.
12. Invalid memory access and `SIGSEGV`.
13. Kernel-mode page faults.
14. Practical debugging and source-code tracing.

## **1. What exactly is a page fault?**

Let's start with a simple example.

Suppose an application executes:

```c
int *ptr = (int *)0x40000000;

*ptr = 100;
```

The CPU attempts to write the value `100` to virtual address:

```plaintext
0x40000000
```

Before completing this operation, the MMU needs to translate the virtual address into a physical address.

Suppose the page-table entry for this address is invalid.

The CPU cannot complete the memory access normally.

It raises an exception.

That exception is called a **page fault** in the Linux memory-management context.

### **1.1 Page fault does not always mean an error**

This is very important.

A page fault can be a normal part of Linux memory management.

For example, suppose an application requests memory:

```c
char *buffer = malloc(4096);
```

The process may receive a valid virtual address without Linux immediately allocating a physical page.

When the application first accesses the memory:

```c
buffer[0] = 'A';
```

The MMU may find that no valid physical-page mapping exists.

It raises a fault.

Linux handles the fault, allocates a physical page and installs a mapping.

The original instruction can then execute successfully.

So:

- Page fault handled successfully → application continues.
- Page fault cannot be resolved → application may receive `SIGSEGV` or another signal.
- Some kernel-mode faults indicate serious kernel bugs and can result in an oops or panic.

## **2. Why does the CPU generate a page fault?**

There are several important situations.

### **Case 1: Translation fault**

The virtual address does not currently have a valid translation at the required page-table level.

Example:

```plaintext
Virtual address: 0x40000000

Page table:

Entry: Invalid
```

The MMU cannot complete translation.

Linux may need to allocate or load a page.

### **Case 2: Permission fault**

The translation exists, but the access violates the configured permissions.

Example:

```plaintext
Page-table permissions:

Read  = Allowed
Write = Not allowed
```

The application tries:

```c
*ptr = 100;
```

The MMU detects a write-permission violation and raises an exception.

Linux checks whether the VMA allows writing.

If it does, the kernel may need to update the mapping or perform a COW operation.

If it does not, the access is invalid.

### **Case 3: Copy-on-Write fault**

Suppose two processes share a physical page after `fork()`.

Linux makes the shared mapping read-only for COW purposes.

When one process writes to it, a permission fault occurs.

Linux allocates a private page, copies the original contents and updates the mapping.

### **Case 4: Access-flag fault**

ARM64 page-table entries include an Access Flag.

Depending on the configuration and hardware capabilities, an access to a page whose Access Flag is not set can trigger an Access Flag fault.

Linux can update the entry and allow the access if appropriate.

### **Case 5: File-backed page not present**

Suppose an application maps a file:

```c
mmap(...);
```

The application accesses a file-backed page that is not currently resident in RAM.

Linux may need to locate the corresponding page in the page cache or read the data from storage.

## **3. ARM64 exception levels: where does the page fault happen?**

Before understanding Linux code, we need to understand ARM64 exception levels.

You learned these in Chapter 03.

| Exception level | Typical purpose           |
| --------------- | ------------------------- |
| EL0             | Userspace application     |
| EL1             | Linux kernel              |
| EL2             | Hypervisor                |
| EL3             | Secure monitor / firmware |

In a normal Android/Linux system:

```plaintext
Application executes at EL0
Linux kernel executes at EL1
```

Now consider an application accessing an unmapped virtual address.

The CPU detects the problem and generates a synchronous exception.

The exception is taken to the privileged level configured to handle the relevant fault.

For a normal Linux userspace page fault, the exception is handled at EL1.

**ARM64 page-fault exception**

**EL0 — Userspace**

Application executes a load or store.

Synchronous exception

**EL1 — Linux kernel**

Exception entry and page-fault resolution.

**Return to EL0**

The original instruction is retried if the fault was resolved.

A useful distinction:

- A page fault caused by an application access is generally handled by the kernel at EL1.
- A page fault caused by a kernel access can also be handled at EL1, but its resolution rules are different.

## **4. Important ARM64 exception registers**

When an exception occurs, ARM64 provides information to the exception handler through system registers.

Four registers are especially important.

### **4.1 ESR_EL1 — Exception Syndrome Register**

This register tells the kernel what kind of exception occurred.

For a page fault, it provides information such as:

- Exception class.
- Fault status code.
- Whether the data access was a read or write, for applicable data-abort exceptions.
- Other syndrome information.

The kernel uses this information to determine why the CPU generated the exception.

### **4.2 FAR_EL1 — Fault Address Register**

This register contains the virtual address associated with the fault, when the architecture reports it as valid.

Example:

```plaintext
FAR_EL1 = 0x40000000
```

This tells Linux which virtual address caused the fault.

It is particularly important because Linux needs to find the VMA containing that address.

### **4.3 ELR_EL1 — Exception Link Register**

This register stores the return address associated with the exception.

It allows the processor to return to the appropriate instruction location after the exception is handled.

For a faulting memory instruction, the instruction can normally be retried after successful resolution.

### **4.4 SPSR_EL1 — Saved Program Status Register**

This register saves the previous processor state when the exception is taken to EL1.

It includes information such as the previous exception level and processor execution state.

### **4.5 Summary**

| Register   | Purpose                                 |
| ---------- | --------------------------------------- |
| `ESR_EL1`  | Why did the exception happen?           |
| `FAR_EL1`  | Which virtual address caused the fault? |
| `ELR_EL1`  | Where should execution resume?          |
| `SPSR_EL1` | What was the previous processor state?  |

A simplified view:

```plaintext
           Page fault occurs
                  |
                  v
          ARM64 exception entry
                  |
        +---------+---------+
        |         |         |
        v         v         v
     ESR_EL1   FAR_EL1   ELR_EL1
        |         |         |
        v         v         v
      Reason   Fault VA   Return PC
        |
        v
  Linux fault handler
```

**Important:** These registers are hardware exception-state registers. Linux reads them as part of exception handling; an ordinary driver should not manipulate them to resolve page faults.

## **5. Translation fault versus permission fault**

This distinction is very important when debugging ARM64 systems.

Let's understand it with two examples.

### **5.1 Translation fault**

Suppose an application accesses:

```plaintext
VA = 0x40000000
```

The MMU walks the page tables and discovers that an entry required for translation is invalid.

For a 4 KB granule, ARM64 reports a translation fault with a fault-status code identifying the level at which the walk failed.

Conceptually:

```plaintext
CPU accesses 0x40000000
           |
           v
       MMU walk
           |
           v
   Required table entry
       is invalid
           |
           v
    Translation fault
           |
           v
       Linux handler
```

Linux checks whether the address belongs to a valid VMA.

If it does, Linux may allocate a page or retrieve data from a backing file.

### **5.2 Permission fault**

Now suppose the page is already mapped.

```plaintext
VA 0x40000000
       |
       v
Physical page A
```

But its page-table entry allows reading and does not allow writing.

The application executes:

```c
*ptr = 100;
```

The MMU finds the mapping but rejects the write.

```plaintext
CPU tries to write
          |
          v
MMU finds valid mapping
          |
          v
Write permission denied
          |
          v
Permission fault
          |
          v
Linux checks VMA permissions
```

Linux may resolve the fault if it is a legitimate operation, such as COW.

Otherwise, the process gets a protection error.

### **5.3 ARM64 fault-status categories**

For translation faults, access-flag faults and permission faults, the Data Fault Status Code (DFSC) in the exception syndrome identifies the fault category and translation level.

For example, in the ARM architecture's standard fault-status encoding:

| DFSC range  | Meaning           |
| ----------- | ----------------- |
| `0x04–0x07` | Translation fault |
| `0x08–0x0B` | Access flag fault |
| `0x0C–0x0F` | Permission fault  |

The low bits identify the translation-table level.

These values describe the standard ARM64 fault-status encoding; the kernel must interpret them together with the exception class and other syndrome bits.

### **5.4 How does Linux know whether it was a read or write?**

For applicable data-abort exceptions, the syndrome includes the WnR bit.

Conceptually:

```plaintext
WnR = 0  -> Read access
WnR = 1  -> Write access
```

This is important because Linux needs to know whether the operation was permitted by the VMA.

For example:

```plaintext
VMA allows read but not write.

Read  -> permitted
Write -> not permitted
```

The kernel uses the fault information to determine the correct response.

## **6. ARM64 exception entry: how does control enter Linux?**

Now let's connect the hardware exception to actual Linux source code.

Suppose an application executes:

```c
*ptr = 100;
```

The MMU detects a translation fault.

What happens next?

The processor takes the exception to EL1 and uses the appropriate exception vector.

ARM64 has an exception vector table.

The Linux implementation is primarily located in:

```plaintext
arch/arm64/kernel/entry.S
```

The vector table is associated with:

```plaintext
vectors
```

Let's understand the high-level flow.

**ARM64 exception-entry sequence**

1. **CPU detects a memory fault**

   The MMU reports an exception condition.
2. **Processor enters EL1**

   Hardware records exception information in the relevant system registers.
3. **Exception vector selected**

   The CPU branches to the appropriate vector-table entry.
4. **Linux entry assembly executes**

   `arch/arm64/kernel/entry.S` contains the low-level exception-entry code.
5. **Register state is saved**

   Linux builds a `struct pt_regs` representation of the interrupted execution context.
6. **C exception handler is called**

   The exception handling code interprets the syndrome and dispatches the fault.

### **6.1 What is&#x20;**`struct pt_regs`**?**

When Linux enters an exception handler, it needs to preserve the interrupted register state.

The kernel uses:

```c
struct pt_regs
```

You can find the ARM64 definition in:

```plaintext
arch/arm64/include/asm/ptrace.h
```

It contains saved register information, including general-purpose registers and exception-return state.

A simplified conceptual structure:

```c
struct pt_regs {
    unsigned long regs[31];

    unsigned long sp;
    unsigned long pc;
    unsigned long pstate;

    /* Other architecture-specific details */
};
```

This is an educational representation; the exact layout and additional members are defined by the architecture's actual header.

Why is this necessary?

Because Linux must preserve the state of the interrupted application or kernel code while handling the exception.

After resolving the fault, the kernel can restore that state and return.

## **7. Linux page-fault handling: the software path**

Now we reach the main part of this chapter.

The hardware has generated an exception.

Linux must decide whether the fault can be resolved.

For ARM64, an important source file is:

```plaintext
arch/arm64/mm/fault.c
```

The generic memory-management fault-handling code is primarily in:

```plaintext
mm/memory.c
```

### **7.1 High-level ARM64 fault path**

A simplified view of the path is:

```plaintext
ARM64 MMU detects fault
          |
          v
Exception vector
          |
          v
entry.S
          |
          v
C exception handling
          |
          v
do_mem_abort()
          |
          v
Fault classification / dispatch
          |
          v
do_page_fault()
          |
          v
Find VMA and validate access
          |
          v
handle_mm_fault()
```

The exact dispatch functions and names can differ across kernel versions. Some faults are handled by specialized handlers instead of the normal page-fault path.

### **7.2 What does&#x20;**`do_mem_abort()`**&#x20;do?**

The ARM64 fault-handling code uses `do_mem_abort()` to handle memory-abort exceptions.

Conceptually, it:

1. Receives the fault address and exception syndrome.
2. Determines the fault type.
3. Dispatches to the appropriate handler.
4. Passes the saved register state.

This is where the kernel starts interpreting the hardware exception as a Linux memory-management event.

### **7.3 What does&#x20;**`do_page_fault()`**&#x20;do?**

For a normal page fault, the architecture-specific page-fault handler is responsible for connecting ARM64 fault information with the generic Linux MM subsystem.

It needs to determine:

- Which virtual address caused the fault?
- Was it a read or write?
- Did it originate from userspace or kernel mode?
- Does the process have a valid memory region covering that address?
- Is the requested operation permitted?

It then proceeds to generic memory-management handling when appropriate.

### **7.4 Why is there architecture-specific and generic code?**

Because Linux supports multiple CPU architectures.

For example:

```plaintext
ARM64
  arch/arm64/mm/fault.c
           |
           v
     Generic MM
       mm/memory.c


x86
  arch/x86/mm/fault.c
           |
           v
     Generic MM
       mm/memory.c
```

The CPU exception mechanism is architecture-specific.

But concepts such as:

- VMAs.
- Anonymous pages.
- File-backed pages.
- COW.
- Physical page allocation.

are managed largely by generic Linux memory-management code.

This is a very important Linux kernel architecture principle.

## **8. What is&#x20;**`handle_mm_fault()`**?**

This is one of the most important functions to understand in this chapter.

It is part of the generic Linux MM subsystem.

The function is declared through the memory-management headers and implemented in:

```plaintext
mm/memory.c
```

Conceptually, it receives information about:

- The VMA.
- The faulting virtual address.
- The requested fault operation.
- The execution context.

A simplified illustrative call:

```c
fault = handle_mm_fault(vma, address, flags, regs);
```

The exact function signature and surrounding calling convention vary with kernel version.

### **8.1 What does&#x20;**`handle_mm_fault()`**&#x20;do?**

It handles the fault using the generic Linux memory-management machinery.

Depending on the fault, it may:

1. Locate or allocate the relevant page-table levels.
2. Inspect the existing page-table entry.
3. Allocate an anonymous physical page.
4. Locate a file-backed page.
5. Resolve a COW fault.
6. Update page-table entries.
7. Return fault status to the architecture-specific handler.

Let's look at the simplified internal flow.

```plaintext
handle_mm_fault()
       |
       v
__handle_mm_fault()
       |
       v
Walk page-table levels
       |
       v
handle_pte_fault()
       |
       +---------------------+
       |          |          |
       v          v          v
   No PTE      File fault   Write-protect
   mapping     / mapping    fault
       |          |          |
       v          v          v
 Anonymous    File-backed    COW or
 page fault   page handling  protection
```

The actual implementation includes more conditions and specialized paths.

### **8.2 What is&#x20;**`vm_fault_t`**?**

You may see a return type such as:

```c
vm_fault_t
```

This is a Linux fault-result type.

It contains flags that describe the outcome of fault handling.

For example, a fault handler can indicate that:

- The fault was handled.
- A retry is required.
- The operation needs to be completed differently.
- An error occurred.
- A signal should be delivered.

It is not simply a Boolean success/failure result.

## **9. Case study 1: Anonymous page fault**

Let's trace a normal anonymous memory access.

Application code:

```c
#include <stdlib.h>

int main(void)
{
    int *ptr = malloc(sizeof(int));

    if (!ptr)
        return 1;

    *ptr = 100;

    return 0;
}
```

Assume the allocator has obtained a new anonymous virtual page for this allocation, and that page has not yet been backed by a physical page.

### **Step 1: Application requests memory**

```c
int *ptr = malloc(sizeof(int));
```

The allocator may obtain or reuse a virtual memory region.

Linux has a VMA covering the relevant address.

At this point, the physical page may not have been allocated.

### **Step 2: Application writes to the memory**

```c
*ptr = 100;
```

The CPU generates a store to the virtual address.

### **Step 3: MMU checks the page table**

Suppose the required PTE is not present.

The CPU raises a translation fault.

### **Step 4: ARM64 exception entry**

Linux enters the ARM64 exception handler.

The kernel obtains the faulting address and syndrome information.

### **Step 5: Linux finds the VMA**

The kernel looks for a VMA covering the faulting address.

Suppose the VMA allows both reading and writing.

The access is valid.

### **Step 6: Linux allocates a physical page**

The generic MM subsystem obtains a physical page, normally through the page allocator.

You learned about this in Chapter 06.

Conceptually:

```c
struct page *page;

page = alloc_page(GFP_HIGHUSER_MOVABLE);
```

This is an illustrative example of page allocation; the actual fault path uses its own allocation and accounting logic.

The allocated page is initialized appropriately for anonymous memory.

### **Step 7: Linux installs the page-table mapping**

The kernel creates the appropriate page-table entry.

Conceptually:

```plaintext
Virtual address 0x40000000
          |
          v
      Page table
          |
          v
    Physical page A
```

The entry contains the relevant permissions and attributes.

### **Step 8: Return to application**

Linux completes exception handling.

The CPU returns to the application.

The original store instruction is retried.

Now the translation succeeds, and the value `100` is written.

**Anonymous page fault: before and after**

**Before fault**

Virtual page

No physical mapping

VMA exists; required PTE is not present.

Page fault resolved by Linux

**After fault**

Virtual page

Mapped

PTE points to an allocated physical page.

## **10. Case study 2: File-backed page fault**

Now suppose an application maps a file into memory.

Example:

```c
void *ptr = mmap(NULL, 4096,
                 PROT_READ,
                 MAP_PRIVATE,
                 fd,
                 0);
```

The virtual address range is associated with a file.

Suppose the application reads from it:

```c
char value = ((char *)ptr)[0];
```

But the file's corresponding data is not currently resident in memory.

What happens?

### **Step 1: CPU generates a read**

```plaintext
Application reads file mapping
              |
              v
        MMU checks PTE
              |
              v
       PTE not present
              |
              v
       Translation fault
```

### **Step 2: Linux finds the VMA**

The VMA is file-backed.

It contains information identifying the associated file and mapping.

### **Step 3: Linux follows the file-backed fault path**

The generic fault-handling code invokes the appropriate mapping operations.

For a typical file-backed mapping, the page-cache fault machinery can retrieve the required page.

A commonly encountered function in this area is:

```c
filemap_fault()
```

It is associated with the file-mapping and page-cache machinery.

### **Step 4: Find data in page cache or read it**

Two possibilities:

**Case A: Data is already in page cache**

Linux can use the existing page.

**Case B: Data is not in page cache**

Linux may need to initiate storage I/O to bring the data into memory.

The task can be suspended while the I/O completes.

### **Step 5: Install mapping**

Linux establishes the appropriate page-table entry for the file-backed page.

### **Step 6: Resume application**

The read instruction is retried.

The application receives the file data.

**File-backed fault**

**Application accesses mapped file**

**Linux checks page cache**

Cache hit

Reuse resident page.

Cache miss

Read data from storage as needed.

**Install page-table mapping**

This is how memory-mapped files can be accessed without explicitly calling `read()` for every portion of the file.

## **11. Case study 3: Copy-on-Write page fault**

This is another important page-fault scenario.

Suppose a process creates a child:

```c
pid_t pid = fork();
```

Before `fork()`, the parent has a page containing:

```plaintext
value = 100
```

Linux initially allows suitable pages to be shared between the parent and child.

### **11.1 Before fork()**

**Parent process**

**Physical page A**

value = 100

### **11.2 After fork()**

Both processes have their own virtual mappings, but they can refer to the same physical page.

Linux protects the shared mapping from writing so it can detect when a private copy is needed.

**Parent**

Virtual mapping

**Child**

Virtual mapping

**Physical page A**

value = 100

Both mappings share the physical page. The private write protection enables COW.

### **11.3 Child attempts to write**

Now the child executes:

```c
value = 500;
```

The CPU attempts a write.

But the page is currently write-protected.

The MMU raises a permission fault.

### **11.4 Linux recognizes COW**

The kernel examines the VMA and page-table state.

It recognizes that this is a legitimate write to a private mapping that needs a separate physical page.

The kernel can:

1. Allocate a new physical page.
2. Copy the original contents into it.
3. Update the child's page-table entry.
4. Allow the child's write.

### **11.5 After COW**

**Parent**

**Page A**

value = 100

**Child**

**Page B**

value = 500

The parent and child now have separate physical pages.

### **11.6 Which Linux function handles COW?**

A function you will encounter in `mm/memory.c` is:

```c
do_wp_page()
```

The name means *do write-protect page fault*.

It participates in resolving write-protection faults, including COW cases.

The exact current implementation has several paths and optimizations. For example, Linux may sometimes reuse an existing page when it is safe to do so instead of copying it.

The conceptual flow remains:

```plaintext
Write to COW-protected page
             |
             v
       Permission fault
             |
             v
      Linux fault handler
             |
             v
       do_wp_page()
             |
             v
   Allocate/copy if necessary
             |
             v
      Update child PTE
             |
             v
       Retry write
```

## **12. What happens when the address is invalid?**

Now let's consider an actual programming error.

Application code:

```c
int *ptr = NULL;

*ptr = 100;
```

The application tries to write to address zero.

Suppose no valid VMA covers this address.

### **12.1 Linux checks the VMA**

The kernel searches the process's VMAs for a region containing the faulting address.

Conceptually:

```plaintext
Faulting address = 0x00000000
          |
          v
     Find VMA
          |
          v
   Is address covered?
          |
       No
          |
          v
   Invalid userspace access
```

### **12.2 Linux reports a signal**

The kernel normally delivers:

```plaintext
SIGSEGV
```

This is the segmentation fault signal.

A terminal might display:

```plaintext
Segmentation fault (core dumped)
```

Depending on the system's configuration, a core dump may or may not be produced.

### **12.3 Another example: write to a read-only mapping**

Suppose an application creates:

```c
void *ptr = mmap(NULL, 4096,
                 PROT_READ,
                 MAP_PRIVATE | MAP_ANONYMOUS,
                 -1, 0);
```

Then it attempts:

```c
((char *)ptr)[0] = 'A';
```

The mapping does not allow writing.

Linux checks the VMA permissions and rejects the access.

This can also result in `SIGSEGV`.

### **12.4 What is the difference between these two faults?**

| Situation                                | Result                      |
| ---------------------------------------- | --------------------------- |
| Valid VMA, missing anonymous page        | Allocate page and continue  |
| Valid file-backed VMA, page not resident | Find/load page and continue |
| Valid private mapping, COW write         | Resolve COW and continue    |
| No VMA covering address                  | Usually `SIGSEGV`           |
| VMA does not allow requested access      | Usually `SIGSEGV`           |

This is why a page fault must be examined in the context of the VMA and the access type.

## **13. What happens when a page fault occurs in kernel mode?**

Now let's discuss something very important for device-driver engineers.

So far, most examples involved userspace.

But the kernel itself can also generate a page fault.

For example:

```c
char *ptr = NULL;

*ptr = 100;
```

If this code executes in the kernel, the result is not the same as a normal userspace segmentation fault.

It can cause a kernel oops.

### **13.1 Why can the kernel generate a page fault?**

Some examples:

1. Kernel dereferences an invalid pointer.
2. Driver uses memory after it has been freed.
3. Driver accesses an unmapped virtual address.
4. Driver accesses a protected kernel mapping.
5. Kernel accesses userspace memory through a valid user-access mechanism and encounters a fault.

The last example needs special attention.

### **13.2 What happens during copy_from_user()?**

Suppose your character driver executes:

```c
copy_from_user(kernel_buffer, user_buffer, size);
```

The source pointer belongs to userspace.

While copying, the CPU accesses userspace memory from privileged kernel code.

A page fault may happen because the userspace page is not resident or because the supplied pointer is invalid.

Linux has special exception handling for these user-memory accesses.

If the fault is recoverable, Linux may resolve it and continue.

If it cannot be resolved, the copy operation can report a failure, generally resulting in `-EFAULT` at the driver's interface.

This is different from an ordinary kernel NULL-pointer dereference.

### **13.3 What is an exception table?**

Linux uses exception-table mechanisms for certain fault-prone kernel instructions, particularly user-access operations.

The exception-table mechanism provides recovery information for instructions that are allowed to fault.

Conceptually:

```plaintext
Kernel executes copy_from_user()
             |
             v
      Fault on user address
             |
             v
      Exception handling
             |
             v
    Look for exception fixup
             |
        +----+----+
        |         |
      Found     Not found
        |         |
        v         v
   Recover       Kernel error
   safely        handling
        |
        v
  Return copy failure
  when appropriate
```

For a driver engineer, the key lesson is:

**A fault while accessing userspace through the correct API can be recoverable. A fault caused by an invalid kernel pointer is generally a kernel bug.**

### **13.4 What is a kernel oops?**

A kernel oops is an error report produced when the kernel detects a serious problem, such as an unrecoverable invalid memory access.

Example log:

```plaintext
Unable to handle kernel NULL pointer dereference
at virtual address 0000000000000000

Internal error: Oops: ...
```

The system may continue running, but the affected task or kernel execution path can be terminated or left in an inconsistent state.

A panic can occur if the failure is fatal or if the system is configured to panic on an oops.

## **14. Important functions to recognize in the Linux source**

Now let's build a useful source-code map.

These are the functions and areas you should become familiar with.

| Function / area       | Purpose                                        | Source area             |
| --------------------- | ---------------------------------------------- | ----------------------- |
| `do_mem_abort()`      | ARM64 memory-abort exception dispatch          | `arch/arm64/mm/fault.c` |
| `do_page_fault()`     | ARM64 page-fault handling                      | `arch/arm64/mm/fault.c` |
| `handle_mm_fault()`   | Generic MM fault entry                         | `mm/memory.c`           |
| `__handle_mm_fault()` | Generic multi-level page-table fault handling  | `mm/memory.c`           |
| `handle_pte_fault()`  | Handles the lowest-level PTE fault cases       | `mm/memory.c`           |
| `do_anonymous_page()` | Handles anonymous page faults                  | `mm/memory.c`           |
| `do_fault()`          | Handles applicable file-backed faults          | `mm/memory.c`           |
| `do_wp_page()`        | Handles write-protection faults, including COW | `mm/memory.c`           |
| `filemap_fault()`     | File-backed page-cache fault handling          | `mm/filemap.c`          |

Function names and call paths may differ in newer or older kernel releases. Use your BSP source version when tracing.

### **14.1 A simplified source-code call graph**

```plaintext
arch/arm64/kernel/entry.S
              |
              v
      ARM64 exception entry
              |
              v
      arch/arm64/mm/fault.c
              |
              v
        do_mem_abort()
              |
              v
       do_page_fault()
              |
              v
       handle_mm_fault()
              |
              v
      __handle_mm_fault()
              |
              v
      handle_pte_fault()
              |
      +-------+---------+
      |       |         |
      v       v         v
  Anonymous  File      Write
   fault     fault    protection
      |       |         |
      v       v         v
  Physical  Page       COW /
   page     cache    do_wp_page()
```

This is a conceptual map, not a guaranteed exact call graph for every kernel version or fault type.

## **15. Practical source-code exploration**

If you have downloaded a Linux kernel source tree, open its root directory.

First check the version:

```bash
make kernelversion
```

Then examine the ARM64 fault handler:

```bash
vim arch/arm64/mm/fault.c
```

Search for:

```bash
grep -n "do_mem_abort" arch/arm64/mm/fault.c
grep -n "do_page_fault" arch/arm64/mm/fault.c
```

Examine the exception entry code:

```bash
vim arch/arm64/kernel/entry.S
```

Search for exception vectors and memory-abort handling:

```bash
grep -n "vectors" arch/arm64/kernel/entry.S
```

Explore the generic MM implementation:

```bash
grep -n "handle_mm_fault" mm/memory.c
grep -n "__handle_mm_fault" mm/memory.c
grep -n "handle_pte_fault" mm/memory.c
grep -n "do_anonymous_page" mm/memory.c
grep -n "do_wp_page" mm/memory.c
```

Explore file-backed fault handling:

```bash
grep -n "filemap_fault" mm/filemap.c
```

### **15.1 Recommended source-reading order**

Do not try to understand all of `mm/memory.c` in one sitting.

Read in this order:

1. `arch/arm64/kernel/entry.S` — understand exception entry.
2. `arch/arm64/mm/fault.c` — understand ARM64 fault dispatch.
3. `mm/memory.c` — understand generic fault handling.
4. `mm/filemap.c` — understand file-backed faults.
5. `mm/page_alloc.c` — understand how physical pages are obtained.

## **16. Practical experiment: trigger a page fault**

Let's write a small userspace program that demonstrates demand paging.

This program maps one page and writes to it.

```c

#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void)
{
    size_t page_size = sysconf(_SC_PAGESIZE);

    printf("Page size: %zu bytes\n", page_size);

    /*
     * Create an anonymous virtual memory mapping.
     * Linux may not allocate a physical page immediately.
     */
    char *buffer = mmap(NULL,
                        page_size,
                        PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS,
                        -1,
                        0);

    if (buffer == MAP_FAILED) {
        perror("mmap failed");
        return 1;
    }

    printf("Mapped virtual address: %p\n", (void *)buffer);

    printf("Press Enter before accessing memory...\n");
    getchar();

    /*
     * First write to this page.
     * If the page is not backed yet, this can trigger
     * an anonymous page fault.
     */
    buffer[0] = 'A';

    printf("First write completed: %c\n", buffer[0]);

    printf("Press Enter before exiting...\n");
    getchar();

    munmap(buffer, page_size);

    return 0;
}

```

Compile:

```bash
gcc page_fault_demo.c -o page_fault_demo
```

Run:

```bash
./page_fault_demo
```

In another terminal, inspect the process:

```bash
cat /proc/<PID>/maps
cat /proc/<PID>/smaps
```

You can also inspect page residency using `mincore()` in a separate experiment or use a debugger and performance tools to investigate faults.

**Important:** You cannot assume every first write produces a new physical-page allocation. The allocator, kernel configuration and existing mapping state can affect what happens. The experiment demonstrates the concept, not a guaranteed one-fault-per-write rule.

## **17. How to debug page faults on an Android/Linux BSP**

When you encounter a memory fault on your development board, collect information systematically.

### **17.1 Check kernel logs**

```bash
dmesg | tail -100
```

On Android:

```bash
adb shell dmesg
```

Depending on Android permissions and build configuration, access to `dmesg` may be restricted.

Look for:

```plaintext
Unable to handle kernel paging request
```

or:

```plaintext
Unable to handle kernel NULL pointer dereference
```

or:

```plaintext
Internal error: Oops
```

### **17.2 Identify the fault address**

A log may contain something like:

```plaintext
Unable to handle kernel paging request
at virtual address ffff000012345678
```

This address is important.

Ask:

- Is it a userspace address?
- Is it a kernel virtual address?
- Does it belong to a valid VMA?
- Does it belong to the kernel direct map?
- Is it a vmalloc address?
- Was the memory already freed?

### **17.3 Identify the program counter**

Look for the PC in the exception report.

Example:

```plaintext
pc : my_driver_read+0x48/0x100
lr : my_driver_read+0x20/0x100
```

You can use `addr2line` with the correct unstripped kernel or module ELF file:

```bash
aarch64-linux-gnu-addr2line \
    -e my_driver.ko \
    -f -C \
    <offset>
```

Use the appropriate symbol and offset for the reported address. For a module, make sure you account for its load address and relocation information when resolving an absolute runtime PC.

### **17.4 Useful debugging configurations**

| Configuration            | What it helps detect                       |
| ------------------------ | ------------------------------------------ |
| `CONFIG_KASAN`           | Out-of-bounds and use-after-free bugs      |
| `CONFIG_KFENCE`          | Sampled memory safety errors               |
| `CONFIG_DEBUG_VM`        | Additional VM consistency checks           |
| `CONFIG_DEBUG_PAGEALLOC` | Certain invalid page accesses              |
| `CONFIG_PAGE_OWNER`      | Physical page allocation ownership         |
| `CONFIG_DEBUG_VIRTUAL`   | Certain invalid virtual-address operations |

These configurations add overhead, so they are usually selected for debugging builds rather than production builds.

## **18. Common page-fault mistakes in driver development**

Here are some practical situations you should learn to recognize.

### **Mistake 1: Dereferencing an invalid pointer**

```c
struct device_data *data = NULL;

data->temperature = 25;
```

This can result in a kernel NULL-pointer dereference.

Always validate allocations and pointers.

### **Mistake 2: Accessing memory after freeing it**

```c
char *buffer = kmalloc(100, GFP_KERNEL);

kfree(buffer);

buffer[0] = 'A';  /* BUG */
```

This is a use-after-free.

The physical page might have been reused for another allocation.

### **Mistake 3: Using&#x20;**`GFP_KERNEL`**&#x20;in an interrupt handler**

```c
static irqreturn_t my_irq_handler(int irq, void *dev_id)
{
    void *ptr = kmalloc(1024, GFP_KERNEL); /* Wrong */

    return IRQ_HANDLED;
}
```

`GFP_KERNEL` may sleep.

A hard IRQ handler must not perform sleeping allocations.

Prefer allocating memory ahead of time and reusing it in the interrupt handler. If an atomic allocation is genuinely necessary, understand the limitations of `GFP_ATOMIC`.

### **Mistake 4: Directly accessing userspace pointers**

```c
static ssize_t my_read(struct file *file,
                       char __user *buf,
                       size_t count,
                       loff_t *offset)
{
    buf[0] = 'A'; /* Wrong */
    return 1;
}
```

Use:

```c
copy_to_user()
```

### **Mistake 5: Confusing virtual and physical addresses**

```c
dma_addr_t dma_addr = (dma_addr_t)buffer; /* Wrong */
```

A CPU virtual address is not automatically a DMA address.

Use the Linux DMA API.

This is especially important for USB, I2C, SPI, camera and display drivers.

## **19. Knowledge check — Chapter 09**

Try these questions to check your understanding.

**Chapter 09 quiz**

0/8 answered

**1. Which register contains the ARM64 exception syndrome?**

FAR_EL1

ESR_EL1

ELR_EL1

TTBR0_EL1

**2. Which register provides the faulting virtual address when valid?**

FAR_EL1

SPSR_EL1

MAIR_EL1

TTBR1_EL1

**3. Which file contains ARM64 fault-handling code?**

mm/slub.c

arch/arm64/mm/fault.c

mm/vmalloc.c

drivers/base/core.c

**4. Which function is an important entry into generic MM fault handling?**

kmalloc()

handle_mm_fault()

ioremap()

schedule()

**5. What can happen during an anonymous page fault?**

Linux allocates a physical page and establishes a mapping

Linux always reboots

Linux disables the MMU

Linux always sends SIGSEGV

**6. Which function is associated with COW write-protection fault handling?**

filemap_fault()

do_wp_page()

vfree()

copy_to_user()

**7. What is a typical outcome of an invalid userspace memory access?**

Automatic driver reset

SIGSEGV

Always a kernel panic

Automatic DMA mapping

**8. Why can copy_from_user() recover from some page faults?**

It disables the MMU

Linux has special user-access fault handling and exception fixups

It uses physical addresses directly

It always runs in interrupt context

Check answers

## **20. What you should understand before moving forward**

You should now be able to explain this complete sequence without memorizing it:

```plaintext
1. Application accesses virtual address
                  |
                  v
2. ARM64 MMU performs translation
                  |
                  v
3. Required translation/permission check fails
                  |
                  v
4. CPU generates synchronous exception
                  |
                  v
5. ESR_EL1 and FAR_EL1 provide fault information
                  |
                  v
6. ARM64 exception entry executes
                  |
                  v
7. Linux architecture-specific fault handler
                  |
                  v
8. Find the process VMA and check permissions
                  |
                  v
9. handle_mm_fault()
                  |
                  v
10. Allocate/find physical page or resolve COW
                  |
                  v
11. Update page-table entries
                  |
                  v
12. Return and retry instruction
```

**The key idea:** The CPU detects the fault, but Linux decides how to resolve it. The MMU provides the hardware mechanism; the Linux memory-management subsystem provides the policy and implementation for allocating, locating and mapping pages.

## **Next chapter**

Chapter 09 completed

# **Chapter 10 — Linux Memory Mapping: mmap(), munmap(), mprotect() and Driver mmap()**

We will study how virtual memory mappings are created, modified and removed.

Topics:

1. How `mmap()` works internally.
2. `brk()` versus `mmap()`.
3. `munmap()` and releasing mappings.
4. `mprotect()` and page permissions.
5. Shared versus private mappings.
6. Anonymous versus file-backed mappings.
7. `/dev/mem` and MMIO mapping considerations.
8. Implementing `.mmap` in a character driver.
9. `remap_pfn_range()` and related mapping APIs.
10. Mapping DMA buffers into userspace safely.

This next chapter will be especially useful when you start writing real Linux device drivers that need to share buffers between kernel space and userspace.
