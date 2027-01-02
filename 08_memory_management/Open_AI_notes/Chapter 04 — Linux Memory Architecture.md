# **Chapter 04 — Linux Memory Architecture**



Chapter 04 · Started

Linux kernel internals + ARM64



In the previous three chapters, we studied the hardware foundation:

- **Chapter 01:** Computer memory architecture — registers, caches, SRAM, DRAM and memory controller.
- **Chapter 02:** How CPU accesses memory — LDR, STR, AXI, interconnect and DDR transactions.
- **Chapter 03:** ARM memory architecture — MMU, TLB, page tables, exception levels and ARM system registers.

Now we are moving to the Linux kernel itself.

Our objective is to understand:

**How does Linux organize physical memory, virtual memory, kernel memory and user memory?**

We will also connect Linux software structures with the ARM MMU hardware we studied in Chapter 03.

By the end of this chapter, you should be able to draw the overall Linux memory architecture and explain what happens when a user application or kernel driver accesses memory.

# **4.1 First understand: What does Linux memory management actually manage?**

Imagine an ARM64 Android device with:

- 8 GB physical RAM.
- Multiple CPU cores.
- Android applications.
- Linux kernel.
- GPU.
- USB controller.
- Display controller.
- DMA-capable peripherals.

All these components need memory.

For example:

| Component           | Memory requirement                     |
| ------------------- | -------------------------------------- |
| Android application | Application code, heap, stack          |
| Linux kernel        | Kernel code, data, stacks              |
| Device driver       | Driver structures and buffers          |
| GPU                 | Graphics buffers and other allocations |
| USB controller      | DMA descriptors and data buffers       |
| Filesystem          | Page cache                             |
| Network subsystem   | Network packet buffers                 |

But physical RAM is limited.

Linux must decide:

1. Which process gets memory?
2. Which physical pages are available?
3. Which virtual address maps to which physical page?
4. How should memory be protected?
5. How should unused memory be reclaimed?
6. How should memory be shared?
7. How should devices access memory?

This is the responsibility of the Linux memory-management subsystem.

[Memory Management » ADMIN Magazine](https://images.openai.com/static-rsc-4/XloJW5XZSnuHg4Cu5GAQyvtglOloRCuBEpSTTkDqYwUXOZZPhHjI4SL2Oc28_LTITHQWkFcr3PB2S38_gssUa4LAhbJJ-NtJP7n3kBjHhg4A3p_HOj7UXky61Z2W-IyF4R-WgRF3XL0dvDv3y8eHnOJ8hGZ1QC4xvOEvBTQpY04?purpose=inline)

[admin-magazine.com](https://www.admin-magazine.com/Archive/2014/21/Managing-Linux-Memory?utm_source=chatgpt.com)

Let's understand how Linux organizes all this.

# **4.2 The most important distinction: User space and kernel space**

This is probably the first concept you need to understand properly.

Linux divides the virtual address space into two broad regions:

1. User-space address space.
2. Kernel-space address space.

[bbs.kanxue.com](https://bbs.kanxue.com/thread-217294.htm?utm_source=chatgpt.com)

Let's understand each one.

## **4.2.1 User space**

User space is where normal applications execute.

Examples:

- Android applications and native processes.
- Shell.
- System services.
- User-space libraries.
- Command-line programs.

Suppose you write:

```c
#include <stdlib.h>

int main(void)
{
    int *ptr;

    ptr = malloc(sizeof(int));

    *ptr = 100;

    free(ptr);

    return 0;
}
```

The application executes in user space.

When `malloc()` needs additional memory from the operating system, the C library can request it using system calls such as `brk()` or `mmap()`.

The Linux kernel manages the corresponding virtual memory mappings.

Important:

`malloc()` itself is generally a user-space library function. It is not a Linux kernel memory-allocation API.

## **4.2.2 Kernel space**

Kernel space is the privileged part of the virtual address space used by the Linux kernel.

It contains things such as:

- Kernel code.
- Kernel global variables.
- Kernel stacks.
- Kernel dynamically allocated memory.
- Direct-mapped physical memory.
- `vmalloc` mappings.
- Device register mappings.

For example:

```c
void *buffer;

buffer = kmalloc(4096, GFP_KERNEL);
```

This is a kernel memory allocation.

It returns a kernel virtual address.

The driver can use that address while executing in an appropriate kernel context.

### **User space versus kernel space**

| Feature                          | User space       | Kernel space                        |
| -------------------------------- | ---------------- | ----------------------------------- |
| Typical execution level on ARM64 | EL0              | EL1                                 |
| Address space                    | Process-specific | Kernel mappings                     |
| Privileges                       | Restricted       | Privileged                          |
| Memory allocation                | `malloc()`       | `kmalloc()`, `vmalloc()`            |
| Page-table management            | Kernel-managed   | Kernel-managed                      |
| Direct hardware control          | Restricted       | Available through kernel interfaces |

**Important:** User space and kernel space are not two physically separate RAM chips.

They are different virtual address regions and protection domains, generally backed by the same physical memory system.

# **4.3 How does the Linux kernel divide virtual address space on ARM64?**

Now let's connect Linux with ARM architecture.

In Chapter 03, we learned about:

- TTBR0_EL1.
- TTBR1_EL1.
- Virtual address translation.
- Page tables.

Linux ARM64 generally uses a split virtual address space.

The lower virtual address region is used for user-space mappings.

The upper virtual address region is used for kernel-space mappings.

[docs.arduino.cc](https://docs.arduino.cc/pt/learn/programming/memory-guide/?utm_source=chatgpt.com)

A simplified representation:

```plaintext
Higher virtual addresses
+----------------------------------+
|                                  |
|         Kernel Space             |
|                                  |
|  Kernel code                     |
|  Kernel data                     |
|  Direct mapping                  |
|  vmalloc region                  |
|  vmemmap                        |
|  Kernel modules                  |
|                                  |
+----------------------------------+
|                                  |
|         Unmapped region          |
|                                  |
+----------------------------------+
|                                  |
|         User Space               |
|                                  |
|  Application code                |
|  Heap                            |
|  Shared libraries                |
|  Stack                           |
|  mmap regions                    |
|                                  |
+----------------------------------+
Lower virtual addresses
```

This is a conceptual layout, not a fixed address map. Actual ARM64 virtual address layouts depend on kernel configuration, virtual address width, page size and architecture implementation.

### **How does ARM hardware select the translation table?**

Recall:

- TTBR0_EL1 is used for the lower virtual address range.
- TTBR1_EL1 is used for the upper virtual address range.

For a typical Linux ARM64 system:

```plaintext
User virtual address
        |
        v
    TTBR0_EL1
        |
        v
User page tables


Kernel virtual address
        |
        v
    TTBR1_EL1
        |
        v
Kernel page tables
```

This is the hardware-level relationship.

Linux is responsible for maintaining the page tables that these registers reference.

### **A very important point about process switching**

Suppose we have two applications:

```plaintext
Process A:
Virtual address 0x40000000
        |
        v
Physical page A


Process B:
Virtual address 0x40000000
        |
        v
Physical page B
```

Both processes can use the same virtual address.

But they have different address spaces.

Linux maintains different page-table contexts for these processes.

When the scheduler switches from process A to process B, the kernel switches the user address-space translation context as required.

The kernel mapping is generally shared across processes.

This is a major reason Linux can execute the same kernel code while serving many different processes.

# **4.4 What is a process address space?**

Now let's understand the Linux software structure behind user memory.

Every normal Linux process has an address space.

The kernel represents a process's virtual memory management information using:

```c
struct mm_struct
```

This is one of the most important structures in Linux memory management.

You will encounter it repeatedly when studying the kernel source.

For example, a process has:

- Its own virtual memory mappings.
- Its own page-table root.
- Its own heap.
- Its own stack mappings.
- Its own memory-mapped files.

These are managed through the process's memory-management structures.

[Linternals: Exploring The mm Subsystem via mmap \[0x02\] | sam4k](https://images.openai.com/static-rsc-4/IZLp7DHMzQc3RxrMoeb0invv5ypfjw8u38jhsdbhsUsJ-ycPCJ5OPa1q9kDXHW0mHrs3LrZZxBdSZ4BEDFQoXOL2XIwQ8_pK_FHA7echnhdoVQPf7FhzpHu3ds70I4lA8dcuaGalLEyaPsOnUTcdVIPSyMWEXnhrtZQ8DvpiPU8?purpose=inline)

[sam4k.com](https://sam4k.com/linternals-exploring-the-mm-subsystem-part-2/?utm_source=chatgpt.com)

Let's understand the major regions.

## **4.4.1 Text segment**

Contains executable program instructions.

For example:

```c
int main(void)
{
    return 0;
}
```

The compiled machine instructions are mapped into the process's virtual address space.

Typically, executable text mappings are read-only and executable.

## **4.4.2 Data segment**

Contains initialized global and static variables.

Example:

```c
int global_var = 100;
```

This variable generally resides in the initialized data segment.

## **4.4.3 BSS segment**

Contains uninitialized or zero-initialized global and static variables.

Example:

```c
int global_var;
```

This generally resides in the BSS segment.

## **4.4.4 Heap**

Used for dynamic memory allocation.

Example:

```c
int *ptr = malloc(100);
```

The C library manages its heap using mechanisms such as `brk()` and `mmap()`.

The kernel manages the underlying virtual memory mappings.

## **4.4.5 Stack**

Used for function calls, local variables and saved execution state.

Example:

```c
void function(void)
{
    int local_var = 10;
}
```

The local variable may be stored in a register or on the stack, depending on compiler decisions.

## **4.4.6 Memory-mapped region**

This region can contain:

- Shared libraries.
- Files mapped using `mmap()`.
- Anonymous mappings.
- Shared memory mappings.

### **Process memory layout**

| Region    | Purpose                                  |
| --------- | ---------------------------------------- |
| Text      | Executable instructions                  |
| Data      | Initialized global/static variables      |
| BSS       | Zero-initialized global/static variables |
| Heap      | Dynamic allocation                       |
| mmap area | File-backed and anonymous mappings       |
| Stack     | Function execution and local storage     |

Remember that these are logical process regions. Linux uses virtual memory areas to represent actual mappings, rather than allocating one physically contiguous block for each region.

# **4.5 What is&#x20;**`mm_struct`**?**

Now let's move from conceptual architecture to actual Linux kernel data structures.

Open:

```plaintext
include/linux/mm_types.h
```

Search for:

```c
struct mm_struct
```

This structure represents the memory-management context of a process.

It contains information about:

- Page-table root.
- Virtual memory areas.
- Memory usage statistics.
- Address-space boundaries.
- Memory-management locking and other state.

A simplified conceptual representation:

```c
struct mm_struct {
    struct {
        pgd_t *pgd;
    };

    unsigned long task_size;

    unsigned long start_code;
    unsigned long end_code;

    unsigned long start_data;
    unsigned long end_data;

    unsigned long start_brk;
    unsigned long brk;

    unsigned long start_stack;

    /* Other memory-management fields */
};
```

This is an educational illustration, not the complete current kernel structure. The actual structure is considerably larger and changes across kernel versions and architectures.

Let's understand some of these fields.

| Field         | Meaning                                  |
| ------------- | ---------------------------------------- |
| `pgd`         | Root of the process page-table hierarchy |
| `task_size`   | User address-space limit                 |
| `start_code`  | Start of executable code region          |
| `end_code`    | End of executable code region            |
| `start_data`  | Start of data region                     |
| `end_data`    | End of data region                       |
| `start_brk`   | Initial heap boundary                    |
| `brk`         | Current program break                    |
| `start_stack` | Stack boundary information               |

### **How is&#x20;**`mm_struct`**&#x20;associated with a process?**

Linux uses `task_struct` to represent a task.

A task can be a process or a thread.

One of its important fields is:

```c
struct mm_struct *mm;
```

Conceptually:

**task_struct**

Represents a Linux task

mm pointer

**mm_struct**

Represents the process address space

**Page-table hierarchy**

PGD → P4D → PUD → PMD → PTE

**Physical memory pages**

One important detail:

Threads belonging to the same process normally share the same `mm_struct`.

A kernel thread generally has `mm == NULL` and borrows an active memory context through `active_mm` when appropriate.

This distinction will be useful when studying scheduling and memory management together.

# **4.6 What is a VMA — Virtual Memory Area?**

Now suppose an application has several memory regions:

```plaintext
Text region
Data region
Heap region
Stack region
Shared library region
```

How does Linux represent these regions?

Using:

```c
struct vm_area_struct
```

A VMA describes a continuous range of virtual addresses with common memory properties.

For example:

```plaintext
Virtual address range:

0x40000000 - 0x40010000
```

This could represent a mapped region belonging to a program.

A VMA tracks properties such as:

- Starting virtual address.
- Ending virtual address.
- Access permissions.
- Backing file, if any.
- Mapping-related flags.
- Associated memory-management information.

[linux kernel - does vm_area_struct change when calling malloc? - Unix & Linux Stack Exchange](https://images.openai.com/static-rsc-4/CT2SrRYhIGKY98IlcpZQIz7AEEMzTtxUwfYv1xr_FxUmYePR6BIFedznV-3WNdf288DA1G1GBin_qQVf4fNi73CyNv4LVFFFSmKDnRtmVRc_Fn77WGmsD9829u392bgzby5mok9whImPl6QWY29sRONnJFtJQ9DcKcoNrjQCm3k?purpose=inline)

[unix.stackexchange.com](https://unix.stackexchange.com/questions/610927/does-vm-area-struct-change-when-calling-malloc?utm_source=chatgpt.com)

Let's look at a simplified representation:

```c
struct vm_area_struct {
    unsigned long vm_start;
    unsigned long vm_end;

    unsigned long vm_flags;

    struct mm_struct *vm_mm;

    /* Other fields */
};
```

Again, this is an illustration, not the complete current kernel structure.

### **Example**

Suppose an application executes:

```c
void *ptr = mmap(
    NULL,
    4096,
    PROT_READ | PROT_WRITE,
    MAP_PRIVATE | MAP_ANONYMOUS,
    -1,
    0
);
```

The kernel creates or updates a virtual memory mapping represented by a VMA.

Conceptually:

```plaintext
mm_struct
    |
    +---- VMA 1: Executable code
    |
    +---- VMA 2: Data
    |
    +---- VMA 3: Heap
    |
    +---- VMA 4: Anonymous mmap
    |
    +---- VMA 5: Stack
```

Important distinction:

**Creating a VMA does not necessarily mean Linux has immediately allocated physical RAM for every page in that region.**

Linux can establish a virtual mapping first and allocate physical pages when the application actually accesses the memory.

This is called demand paging.

We will explore it in Chapter 10.

# **4.7 How does Linux represent physical memory?**

Now we move from virtual memory to physical memory.

In previous chapters, we learned that DDR RAM contains the actual data.

Linux needs to manage the physical pages present in this RAM.

How does it do that?

The kernel uses a structure called:

```c
struct page
```

This structure represents a physical page frame managed by the Linux memory-management subsystem.

[【1000个Linux内存知识-004】-物理页表的PFN到底是什么？PFN与struct page有什么关系？（mem_map、page_to_pfn、pfn_to_page）\_linux pfn-CSDN博客](https://images.openai.com/static-rsc-4/DRKDdoJsdEV3pB_ee31BevzJ0MGYYqq45fypA_wgN6VqKEcn1LEylNwA9-mH8igiMLlxAyjiltu-dlhNNuySHb4TtBf9lEhzRdapvQ2wuFFzGeuykgDNhxjVUZ0eHbwrgFqRIke7XIV3Q23XfF-oLDBFcBOsxDzAiVQpdTORDbI?purpose=inline)

[blog.csdn.net](https://blog.csdn.net/essencelite/article/details/132131634?utm_source=chatgpt.com)

For example, suppose the system uses 4 KB pages.

A physical memory region can conceptually be divided into:

```plaintext
Physical RAM
+-------------------+
| Page frame 0      |
| 4 KB              |
+-------------------+
| Page frame 1      |
| 4 KB              |
+-------------------+
| Page frame 2      |
| 4 KB              |
+-------------------+
| Page frame 3      |
| 4 KB              |
+-------------------+
| Page frame 4      |
| 4 KB              |
+-------------------+
```

Each managed page frame has associated metadata represented by `struct page`.

### **What information does&#x20;**`struct page`**&#x20;contain?**

Depending on how a page is used, the metadata supports information such as:

- Page reference count.
- Page flags.
- Mapping relationships.
- Compound-page information.
- Allocator and reclaim state.

Do not think that `struct page` stores the actual 4 KB contents.

It is metadata about a physical page frame.

The actual data resides in the physical memory page itself.

### **Example**

Suppose a process needs a physical page.

Linux allocates a page frame.

Conceptually:

```plaintext
Physical page frame:

PA = 0x80000000

struct page:
    Metadata describing this page
```

The actual physical page can contain:

```plaintext
+---------------------------+
| Application instructions  |
| Application data          |
| Other stored information  |
+---------------------------+
```

The page metadata and page contents are different things.

This distinction is extremely important.

### **Where does Linux define&#x20;**`struct page`**?**

Look inside:

```plaintext
include/linux/mm_types.h
```

Search:

```bash
grep -n "struct page" include/linux/mm_types.h
```

We will explore `struct page` much more deeply when we reach physical memory management.

# **4.8 What is the relationship between&#x20;**`struct page`**&#x20;and page tables?**

This is one of the most important connections in the entire memory-management subsystem.

Let's consider a process accessing a virtual address.

Linux needs to establish a mapping between:

```plaintext
Virtual address → Physical page
```

The page table stores the mapping information.

The physical page has associated metadata represented by `struct page`.

[Linux Device Drivers, 2nd Edition: Chapter 13: mmap and DMA](https://images.openai.com/static-rsc-4/r_0tAsaeAG3lYjI3fY7Jj53DJ7FFN4_xfUFhdJHpVTnbGW3QK1laZAnPHGSoZOtxh05oqfsRO38sRfv7akPy5WaLy8D-nhwssyZPIoWuy8uckNTrfJW3nLvsBJu4_MueF5IVpe8Koc5uWyGOI1_yTFt_ONNwJ1EvBUcn-WhbapY?purpose=inline)

[xml.com](https://www.xml.com/ldd/chapter/book/ch13.html?utm_source=chatgpt.com)

Conceptually:

```plaintext
Virtual address
      |
      v
Page table entry (PTE)
      |
      v
Physical page frame
      |
      v
struct page metadata
```

For example:

```plaintext
Virtual address = 0x40001000

PTE:
    Maps to physical page at 0x80000000

Physical page:
    PFN = 0x80000000 / PAGE_SIZE
```

Here, PFN means Page Frame Number.

For a system with 4 KB pages:

\\[ PFN = \frac{Physical\ Address}{4096} \\]

The page-table entry describes the mapping and access attributes.

The `struct page` represents the kernel's metadata for that physical page frame.

They serve different purposes.

**Important:** Not every physical address has an associated ordinary `struct page`. For example, device MMIO regions generally are not managed as ordinary RAM pages.

# **4.9 Linux page-table hierarchy — PGD, P4D, PUD, PMD and PTE**

In Chapter 03, we studied ARM's hardware translation-table levels.

Now let's understand Linux's software representation.

Linux uses generic page-table terminology:

- PGD — Page Global Directory.
- P4D — Page 4th-level Directory.
- PUD — Page Upper Directory.
- PMD — Page Middle Directory.
- PTE — Page Table Entry.

[Linux 系统中的虚拟内存 - beihai blog](https://images.openai.com/static-rsc-4/e6lzD4iD5gEjvhvA-T0mm0i8t3PfuuCRznvX4YqhaYiGdp7G57K3O40h1qYc9DrlbEZrk6k3vyM3fhW3pADWAaQ4bealy1x8BX9EwmLaQ0Ro5w1_I3SyQJwPeUozb_qHP8_QBaTNdr_osC2i_I_yp9K8uKxSgCt_HZEkXUVKOMw?purpose=inline)

[wingsxdu.com](https://wingsxdu.com/posts/linux/memory-management/virtual-memory/?utm_source=chatgpt.com)

A typical conceptual hierarchy:

```plaintext
PGD
 |
 v
P4D
 |
 v
PUD
 |
 v
PMD
 |
 v
PTE
 |
 v
Physical page
```

But there is an important distinction.

Linux uses a generic five-level software interface, but the actual number of hardware levels depends on the architecture and configuration.

On ARM64, unused generic levels may be folded.

For a common ARM64 4 KB granule and 48-bit VA configuration:

```plaintext
Linux PGD  → Hardware L0
Linux P4D  → Folded
Linux PUD  → Hardware L1
Linux PMD  → Hardware L2
Linux PTE  → Hardware L3
```

This relationship is particularly important when reading generic Linux source code.

You may see a function such as:

```c
p4d_offset()
```

Even if the architecture has no separate hardware P4D level.

Linux provides generic page-table interfaces so common memory-management code can work across different architectures.

### **Why should you care?**

Because as a BSP engineer, you will frequently move between:

```plaintext
mm/memory.c
```

and:

```plaintext
arch/arm64/include/asm/pgtable.h
```

The generic code and architecture-specific code work together.

Understanding this separation will make kernel source-code debugging much easier.

# **4.10 How does the Linux kernel access physical RAM?**

Now let's understand an important concept: **Kernel virtual addresses**.

Suppose a device driver allocates memory:

```c
void *buffer;

buffer = kmalloc(4096, GFP_KERNEL);
```

The returned pointer is a kernel virtual address.

But the actual memory exists in physical RAM.

How does the kernel access it?

Linux ARM64 provides a direct mapping of physical RAM into kernel virtual address space.

This is commonly called the **linear mapping** or **direct mapping**.

[How Does Linux Direct Mapping Work? | Blog](https://images.openai.com/static-rsc-4/_DjVHYS2C43onoeIuW9RDztdBIZgY3NCg1nX6ARS7F4c5aM3c3PBx98pirtmo5qvTW6K1_lVgGkJi7SKh9ArRyKLoGXVvLxAEYoB3OguA_-mijgYAK97GNA2Q5qutVu6E0qpJqZN54mXVD5gGKG58wSaichWYzq71pm0SRtNt3k?purpose=inline)

[u1f383.github.io](https://u1f383.github.io/linux/2025/02/27/how-does-linux-direct-mapping-work.html?utm_source=chatgpt.com)

Conceptually:

```plaintext
Physical RAM
     |
     | Direct mapping
     |
     v
Kernel virtual address
```

For example, imagine:

```plaintext
Physical address: 0x80000000

Kernel virtual address:
0xffff000080000000
```

These are illustrative addresses, not a fixed ARM64 mapping formula.

The kernel can access the physical RAM through its corresponding kernel virtual address.

### **Why do we need direct mapping?**

Because the kernel frequently needs to access physical RAM.

Examples:

- Reading and writing page contents.
- Managing page cache.
- Accessing kernel allocations.
- Managing physical pages.
- Handling memory used by drivers.

A direct mapping makes this convenient.

### **Is every physical address directly mapped?**

No.

The direct mapping is primarily for RAM regions included in the kernel's linear mapping.

It is not a universal mapping of every physical address in the SoC.

Peripheral register regions are handled through appropriate I/O mappings.

We will explore this distinction in the device-memory chapter.

# **4.11 What is&#x20;**`vmalloc`**&#x20;memory?**

Now consider two kernel memory allocation functions:

```c
kmalloc()
```

and:

```c
vmalloc()
```

Both return kernel virtual addresses, but they have different allocation characteristics.

Suppose a driver needs a large memory buffer.

`kmalloc()` generally provides physically contiguous memory for the allocation.

`vmalloc()` provides virtually contiguous memory, but the underlying physical pages do not need to be contiguous.

[Linux kernel memory allocation: kmalloc() vs vmalloc() | Avinash Pal posted on the topic | LinkedIn](https://images.openai.com/static-rsc-4/7QZWMCLtG6Xuu8r4MZvow1CmbtbfhHbZ-Nd3Izus3JUSJT8wc3tGAEODqEtszaSnkjN4j_aJvfGs1svw6R9uuzlMxCfqrWyxzP61UWKo2iPQauaNyftEBA0_iIsgAWrZkyWLFKjhnoVb18StSVvxH4qt7BBfbj5O4SIYJc9gu7Y?purpose=inline)

[linkedin.com](https://www.linkedin.com/posts/avinash-pal-b885a026b_linux-kernel-memorymanagement-activity-7364219949449428992-6X-N?utm_source=chatgpt.com)

Let's understand the difference.

### **kmalloc()**

Example:

```c
void *buffer;

buffer = kmalloc(8192, GFP_KERNEL);
```

Conceptually:

```plaintext
Physical memory:

+---------+---------+
| Page A  | Page B  |
+---------+---------+

Kernel virtual address:

+-------------------+
| Page A + Page B   |
+-------------------+
```

The physical pages are contiguous for this allocation.

### **vmalloc()**

Example:

```c
void *buffer;

buffer = vmalloc(8192);
```

Conceptually:

```plaintext
Physical memory:

+---------+
| Page A  |
+---------+

+---------+
| Page C  |
+---------+

Kernel virtual memory:

+---------+---------+
| Page A  | Page C  |
+---------+---------+
```

The physical pages can be scattered.

But Linux maps them into a continuous kernel virtual address range.

### **Comparison**

| Feature             | kmalloc                         | vmalloc                                            |
| ------------------- | ------------------------------- | -------------------------------------------------- |
| Virtual continuity  | Yes                             | Yes                                                |
| Physical continuity | Yes                             | Not required                                       |
| Typical use         | Small/medium kernel allocations | Larger virtual allocations                         |
| Mapping             | Commonly direct-mapped memory   | Additional virtual mapping                         |
| DMA suitability     | Depends on DMA requirements     | Not directly suitable as one contiguous DMA buffer |

One very important driver-development point:

Never assume that a kernel virtual address is a DMA address.

Use the Linux DMA API to obtain and manage device-accessible DMA addresses.

We will study this in the DMA chapter.

# **4.12 Kernel memory versus user memory — One practical example**

Let's connect everything with an actual driver scenario.

Imagine an Android application wants to communicate with a USB device.

The application runs in user space.

The USB driver runs in kernel space.

The application may submit data through a system call or a subsystem interface.

The kernel handles the request.

Conceptually:

**Android application — EL0**

User virtual address space

System call / USB subsystem interface

**Linux kernel — EL1**

USB core and device driver

**Kernel memory**

Kernel buffers, DMA mappings and descriptors

**USB controller hardware**

Device register access and DMA transactions

Notice that the user-space pointer and kernel-space pointer are not automatically interchangeable.

The kernel must use appropriate mechanisms to access user memory safely.

Examples include:

```c
copy_from_user()
copy_to_user()
```

These functions are used to transfer data between user and kernel address spaces.

Similarly, device drivers must use the DMA API to manage memory accessed by hardware.

This brings together several concepts from our earlier chapters.

# **4.13 Important Linux memory-management source files**

Now let's establish a source-code map.

When studying Linux memory management, you should know where the important code resides.

| Source file                        | Responsibility                                       |
| ---------------------------------- | ---------------------------------------------------- |
| `include/linux/mm_types.h`         | `mm_struct`, `vm_area_struct`, `struct page`         |
| `include/linux/mm.h`               | General memory-management definitions and interfaces |
| `mm/memory.c`                      | Page-table and virtual memory operations             |
| `mm/mmap.c`                        | Memory mappings and VMA management                   |
| `mm/page_alloc.c`                  | Physical page allocator                              |
| `mm/vmalloc.c`                     | Kernel virtual memory allocation                     |
| `mm/slub.c`                        | SLUB allocator                                       |
| `arch/arm64/mm/mmu.c`              | ARM64 MMU mappings and initialization                |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table architecture definitions            |

Useful source-code commands:

```bash
# Find mm_struct
grep -n "struct mm_struct" \
    include/linux/mm_types.h

# Find vm_area_struct
grep -n "struct vm_area_struct" \
    include/linux/mm_types.h

# Find struct page
grep -n "struct page" \
    include/linux/mm_types.h

# Find page table functions
grep -n "pgd_offset\|pud_offset\|pmd_offset" \
    include/linux/mm.h
```

For actual development, always use the source corresponding to your target kernel version. Some internal structures and functions change across releases.

# **4.14 Complete Linux memory architecture — Putting everything together**

We have studied several independent concepts. Now let's combine them into one architecture.

[Linux Kernel - Virtual Memory Management |          堇姬 Naup's Blog](https://images.openai.com/static-rsc-4/gooFPWwjaI8IK2Ks3fJzolAj_9lKoW4P-r2hKK9hBQExFliPQ6EIYGgKMKNEx2D6X1xdZI4CnRc6CIfYlKHjg9lBDVzIP5rSEYfGUrX5G7SHUjHz2dnCsGl_305cFscSJvZaGQCu0hvLWlZRpgnxUw8yyHWCyU7L1nfIoMNaWeg?purpose=inline)

[naup.mygo.tw](https://naup.mygo.tw/2025/01/20/LinuxKernel-VirtualMemoryManagement/?utm_source=chatgpt.com)

Here is the complete conceptual relationship:

**User-space application**

EL0 · Virtual addresses · malloc / mmap

**task_struct**

Linux task representation

**mm_struct**

Process memory-management context

**VMA + Page tables**

Virtual mappings and translation information

**ARM64 MMU + TLB**

Hardware translation and permission checking

**Physical memory pages**

Managed through page allocator and struct page metadata

**DDR RAM**

Actual physical memory storage

This is the relationship you should remember.

Notice that we now have two major sides:

**Hardware side**

- ARM CPU.
- MMU.
- TLB.
- Cache.
- Memory controller.
- DDR.

**Software side**

- `task_struct`.
- `mm_struct`.
- `vm_area_struct`.
- Page tables.
- `struct page`.
- Physical page allocator.

Linux software manages memory and configures the hardware to enforce and perform the required translations.

# **4.15 Chapter 04 — Knowledge check**

Before moving ahead, let's test your understanding.

**Chapter 04 quiz**

0/7 answered

**1. Which structure represents a process's memory-management context?**

task_struct

mm_struct

struct page

**2. What does a VMA represent?**

A continuous virtual address region with common properties

A physical DDR chip

A CPU register

**3. What does struct page represent?**

A virtual memory area

Metadata for a physical page frame

A complete process

**4. Which function generally returns physically contiguous kernel memory?**

vmalloc()

mmap()

kmalloc()

**5. Do all processes have independent kernel virtual address mappings?**

Yes, completely independent

No, kernel mappings are generally shared

Linux does not use kernel virtual addresses

**6. What does a PTE describe?**

A page-table mapping at the final page-table level

A DDR refresh operation

A CPU scheduling priority

**7. Does creating a VMA always allocate physical RAM immediately?**

Yes

No

Submit answers

# **Next chapter — Chapter 05: Linux Boot-Time Memory Initialization**

Next chapter in roadmap

Now that we understand Linux memory architecture, we need to answer a very important question:

**When the board powers on, how does Linux discover physical RAM and initialize its memory-management subsystem?**

This is where we will start understanding actual kernel boot code.

Our next chapter will cover:

1. What happens from power-on until Linux starts.
2. Bootloader responsibilities in memory initialization.
3. How the device tree describes physical RAM.
4. How Linux discovers RAM from the device tree.
5. What is `memblock`?
6. Difference between `memblock` and the buddy allocator.
7. How Linux reserves memory during boot.
8. Kernel image placement in physical memory.
9. Initial page tables and early MMU setup.
10. Transition from early memory management to the normal page allocator.

We will follow an actual ARM64 boot sequence:

```plaintext
Power ON
   |
   v
Boot ROM
   |
   v
Bootloader / Firmware
   |
   v
DRAM initialization
   |
   v
Linux kernel entry
   |
   v
Early ARM64 initialization
   |
   v
Device tree parsing
   |
   v
memblock initialization
   |
   v
Physical memory initialization
   |
   v
Buddy allocator
   |
   v
Normal Linux operation
```

One particularly important topic will be understanding why Linux needs `memblock` before it can use the normal physical page allocator.

**Learning progress**

Completed chapters

**4 / 12**

01 · Computer Memory Architecture

02 · How CPU Accesses Memory

03 · ARM Memory Architecture

04 · Linux Memory Architecture

05 · Boot-Time Memory Initialization

Next

**When ready, say:**

"Start Chapter 05 — Linux Boot-Time Memory Initialization."

We are now approaching the actual Linux kernel memory-management implementation.
