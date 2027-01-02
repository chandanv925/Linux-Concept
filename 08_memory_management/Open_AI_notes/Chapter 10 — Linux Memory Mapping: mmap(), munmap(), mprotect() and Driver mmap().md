# **Chapter 10 — Linux Memory Mapping:&#x20;**`mmap()`**,&#x20;**`munmap()`**,&#x20;**`mprotect()`**&#x20;and Driver&#x20;**`mmap()`

In Chapter 09, we learned how a page fault occurs when the CPU cannot complete a memory access, and how Linux resolves it by allocating or locating physical pages and updating page tables.

Now we will learn how those virtual-memory mappings are created in the first place.

This chapter is especially important for Linux kernel and BSP engineers because **memory mapping is one of the mechanisms that allows userspace applications to access memory managed by the kernel or hardware devices.**

For example:

- An application maps a file into its virtual address space.
- An Android graphics application accesses shared buffers.
- A camera driver exposes a buffer to userspace.
- A device driver maps a hardware register region.
- A userspace application accesses a DMA buffer.

We will understand both the userspace API and the kernel implementation.

## **Chapter roadmap**

1. What is memory mapping?
2. Virtual address versus physical address.
3. What exactly does `mmap()` do?
4. Anonymous memory mapping.
5. File-backed memory mapping.
6. `MAP_SHARED` versus `MAP_PRIVATE`.
7. `munmap()` — removing a mapping.
8. `mprotect()` — changing page permissions.
9. How `mmap()` works internally in Linux.
10. What is the `.mmap` file operation?
11. Writing a character driver with `.mmap`.
12. `remap_pfn_range()` and `vm_insert_page()`.
13. Mapping DMA buffers to userspace.
14. Mapping MMIO registers.
15. Debugging memory mappings.
16. Common driver mistakes.

# **1. What is memory mapping?**

First, let's understand the basic idea.

Suppose your application wants to access a memory location.

The CPU does not directly use a physical RAM address for an ordinary userspace load or store.

It uses a virtual address.

The MMU translates that virtual address into a physical address using page tables.

For example:

```plaintext
Application
     |
     | Virtual address
     v
0x40000000
     |
     v
   MMU
     |
     | Page table translation
     v
0x80000000
     |
     v
Physical RAM
```

Here:

- `0x40000000` is the virtual address.
- `0x80000000` is the physical address.

**Memory mapping is the process of establishing a relationship between a virtual address range and an underlying memory object or physical backing.**

That backing might be:

- Anonymous physical memory.
- A file.
- A shared memory object.
- Device memory.
- A DMA buffer.

The important point is that creating a mapping does not necessarily mean immediately allocating physical RAM for every page.

This connects directly to Chapter 09: a later page fault may cause Linux to allocate or locate the physical page.

## **1.1 Who creates the mapping?**

There are two common scenarios.

**Scenario A — Userspace creates a mapping**

An application calls:

```c
mmap();
```

The Linux kernel creates or modifies a virtual-memory area for that process.

**Scenario B — A device driver creates a mapping for userspace**

An application calls `mmap()` on a file descriptor associated with a device driver.

The kernel invokes the driver's `.mmap` callback.

For example:

```plaintext
Application
    |
    | mmap(fd)
    v
Linux VFS
    |
    v
Character device driver
    |
    v
Driver .mmap()
    |
    v
Map memory into userspace
```

We will explore both.

# **2. Important structures involved in memory mapping**

Before looking at `mmap()`, understand these three structures.

## **2.1&#x20;**`struct mm_struct`

Location:

```plaintext
include/linux/mm_types.h
```

This represents a process's memory-management context.

It describes the process address space, including its VMAs and page-table information.

Conceptually:

```plaintext
Process
  |
  v
task_struct
  |
  v
mm_struct
  |
  +----> VMA 1
  |
  +----> VMA 2
  |
  +----> VMA 3
  |
  +----> Page tables
```

A process's threads generally share the same `mm_struct`.

## **2.2&#x20;**`struct vm_area_struct`

This represents a virtual memory area (VMA).

A VMA describes a continuous virtual address range with common attributes.

For example:

```plaintext
VMA:

Start address = 0x40000000
End address   = 0x40004000

Permissions   = Read + Write
Type          = Anonymous
```

This VMA covers 16 KB if the system uses 4 KB pages.

The VMA records information such as:

- Start and end virtual addresses.
- Access permissions.
- Mapping flags.
- Backing file, when applicable.
- File offset.
- Relevant mapping operations.

A VMA does not necessarily mean every page in that range has a present physical-page mapping.

## **2.3 Page tables**

Page tables connect virtual addresses to physical pages.

For a simplified 4 KB page:

```plaintext
Virtual address
       |
       v
Page-table walk
       |
       v
PTE
       |
       v
Physical page frame
```

Remember the distinction:

| Structure        | Responsibility                                          |
| ---------------- | ------------------------------------------------------- |
| `mm_struct`      | Process address-space context                           |
| `vm_area_struct` | Description of a virtual memory region                  |
| Page tables      | Actual virtual-to-physical translations and permissions |

# **3. What exactly does&#x20;**`mmap()`**&#x20;do?**

The userspace API is declared in:

```c
#include <sys/mman.h>
```

A simplified prototype is:

```c
void *mmap(void *addr,
           size_t length,
           int prot,
           int flags,
           int fd,
           off_t offset);
```

Let's understand every argument.

| Argument | Meaning                            |
| -------- | ---------------------------------- |
| `addr`   | Preferred starting virtual address |
| `length` | Number of bytes to map             |
| `prot`   | Memory protection                  |
| `flags`  | Mapping type and behavior          |
| `fd`     | File or device file descriptor     |
| `offset` | Offset in the mapped object        |

Example:

```c
void *ptr = mmap(NULL,
                 4096,
                 PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS,
                 -1,
                 0);
```

Here:

- `NULL`: let the kernel choose the virtual address.
- `4096`: request 4 KB.
- `PROT_READ`: allow reading.
- `PROT_WRITE`: allow writing.
- `MAP_PRIVATE`: private mapping.
- `MAP_ANONYMOUS`: no file backing.
- `-1`: no file descriptor needed for an anonymous mapping.
- `0`: offset.

If successful, `mmap()` returns the starting virtual address.

If unsuccessful, it returns:

```c
MAP_FAILED
```

Do not check against `NULL`; that is a common bug.

## **3.1 What happens internally?**

Let's trace the call.

```plaintext
Application
    |
    | mmap()
    v
C library wrapper
    |
    | mmap system call
    v
Linux kernel
    |
    v
Memory-management system call handling
    |
    v
Create or update VMA
    |
    v
Return virtual address
```

The kernel creates a virtual memory area describing the requested range.

It may not allocate physical pages yet.

This is why the following can be true:

```plaintext
mmap() succeeded
        |
        v
Virtual address is valid
        |
        v
Physical page not allocated yet
```

When the application first accesses the page, the MMU may generate a page fault.

Linux then resolves it using the machinery we studied in Chapter 09.

# **4. Anonymous memory mapping**

Let's study the first important mapping type.

An anonymous mapping is not backed by a regular file.

Example:

```c
void *buffer = mmap(NULL,
                    4096,
                    PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS,
                    -1,
                    0);
```

What does this mean?

The application wants a 4 KB memory region.

Linux creates a VMA.

When the application accesses a page, Linux can allocate an anonymous physical page and map it.

### **4.1 Full event sequence**

```plaintext
Application calls mmap()
          |
          v
Kernel creates VMA
          |
          v
Returns virtual address
          |
          v
Application writes to buffer
          |
          v
CPU accesses virtual address
          |
          v
MMU detects missing mapping
          |
          v
Page fault
          |
          v
Linux allocates physical page
          |
          v
Linux installs PTE
          |
          v
Instruction retries
```

### **4.2 Important point**

Suppose you map 1 MB.

That does not necessarily mean Linux immediately allocates 1 MB of physical RAM.

Physical pages may be allocated as the process accesses the mapping.

This is called demand paging.

### **4.3 Zero-filled memory**

New anonymous memory is presented as zero-filled to userspace.

Linux may use a shared read-only zero page for some initial read accesses and allocate a private physical page when writing is required.

The implementation depends on architecture and kernel configuration.

# **5. File-backed memory mapping**

Now suppose you have a file:

```plaintext
/tmp/data.bin
```

Instead of repeatedly calling `read()`, you can map the file into your virtual address space.

Example:

```c
int fd = open("/tmp/data.bin", O_RDONLY);

void *ptr = mmap(NULL,
                 4096,
                 PROT_READ,
                 MAP_PRIVATE,
                 fd,
                 0);
```

Now the application can access the file using ordinary memory operations.

For example:

```c
char first_byte = ((char *)ptr)[0];
```

Linux connects the VMA to the file's address-space mapping and page-cache machinery.

Conceptually:

```plaintext
Application virtual address
          |
          v
         VMA
          |
          v
      File mapping
          |
          v
      Page cache
          |
          v
      Physical RAM
```

If the required file page is not resident, Linux may read it from storage.

If it is already resident, Linux can use the page-cache page.

### **5.1 Why is this useful?**

Memory mapping is useful for:

- Large files.
- Database engines.
- Shared libraries.
- Efficient file access.
- Shared memory between processes.

It allows programs to use memory-like access to file contents.

**Important:** `close(fd)` after a successful `mmap()` does not automatically remove the mapping. The mapping has its own kernel-managed lifetime.

# **6.&#x20;**`MAP_SHARED`**&#x20;versus&#x20;**`MAP_PRIVATE`

This is one of the most important concepts in memory mapping.

Let's say two processes map the same file.

There are two main ways to do it.

## **6.1 MAP_SHARED**

```c
mmap(NULL, size,
     PROT_READ | PROT_WRITE,
     MAP_SHARED,
     fd, 0);
```

Changes made through a shared mapping can be visible to other mappings of the same underlying object.

For file-backed mappings, modifications may be written back to the file according to the mapping and synchronization semantics.

Example:

```plaintext
Process A
   |
   v
MAP_SHARED
   |
   v
Shared physical page
   ^
   |
MAP_SHARED
   |
Process B
```

Both processes can see changes through their shared mappings, subject to normal synchronization requirements.

For file-backed mappings, use `msync()` when you need explicit control over synchronization of modified mapped data with the backing file.

## **6.2 MAP_PRIVATE**

```c
mmap(NULL, size,
     PROT_READ | PROT_WRITE,
     MAP_PRIVATE,
     fd, 0);
```

This creates a private, copy-on-write mapping.

If the process writes to a page that is shared with the file cache, Linux can create a private copy.

The original file is not modified by those private mapping writes.

```plaintext
Before write:

Process A ----+
              |
              v
          Shared page
              ^
              |
File cache ---+

After private write:

Process A --------> Private page B

File cache -------> Original page A
```

This is connected to the COW mechanism from Chapter 09.

## **6.3 Comparison**

| Feature                          | MAP_SHARED                      | MAP_PRIVATE                      |
| -------------------------------- | ------------------------------- | -------------------------------- |
| Shared backing                   | Yes                             | Initially may share backing      |
| Writes visible to other mappings | Yes, subject to synchronization | Not as private modifications     |
| Writes modify file backing       | Can                             | No                               |
| COW behavior                     | Not for ordinary shared writes  | Yes, when private copy is needed |
| Typical use                      | Shared data                     | Private file view                |

One important distinction: `MAP_PRIVATE` does not mean Linux must copy every page immediately. It can share pages until a private write requires a copy.

# **7.&#x20;**`munmap()`**&#x20;— removing a mapping**

Now let's understand how to release a mapping.

Userspace API:

```c
int munmap(void *addr, size_t length);
```

Example:

```c
void *buffer = mmap(NULL,
                    4096,
                    PROT_READ | PROT_WRITE,
                    MAP_PRIVATE | MAP_ANONYMOUS,
                    -1,
                    0);

if (buffer == MAP_FAILED)
    return 1;

/* Use memory */

munmap(buffer, 4096);
```

What happens inside Linux?

Conceptually:

```plaintext
Application calls munmap()
          |
          v
Kernel locates affected VMA
          |
          v
Remove or split VMA
          |
          v
Remove relevant page-table mappings
          |
          v
Release references to backing pages
          |
          v
Return success
```

There are some important details:

- The requested address must be page-aligned.
- Linux can unmap a subrange of an existing mapping.
- A VMA may be split when only part is unmapped.
- Physical pages are released only when their references and other uses permit it.
- `munmap()` does not necessarily mean the underlying file is deleted.

### **7.1 Example: partial unmapping**

Suppose an application has mapped 16 KB:

```plaintext
0x40000000 - 0x40004000
```

It unmaps the middle 4 KB:

```c
munmap((void *)0x40001000, 4096);
```

Conceptually:

```plaintext
Before:

+---------+---------+---------+---------+
| Page 0  | Page 1  | Page 2  | Page 3  |
+---------+---------+---------+---------+

After:

+---------+---------+---------+---------+
| Page 0  | Unmapped| Page 2  | Page 3  |
+---------+---------+---------+---------+
```

The kernel updates the VMA representation and page tables appropriately.

Accessing the unmapped region afterward will normally cause a fault that cannot be resolved through the original mapping.

# **8.&#x20;**`mprotect()`**&#x20;— changing memory permissions**

Now let's learn about memory protection.

Userspace API:

```c
int mprotect(void *addr,
             size_t len,
             int prot);
```

It changes the protection of pages in an existing mapping.

Example:

```c
mprotect(buffer, 4096, PROT_READ);
```

This changes the specified mapping to read-only.

If the application later attempts:

```c
buffer[0] = 'A';
```

the MMU can detect a permission violation.

Linux checks the mapping permissions and may send `SIGSEGV`.

## **8.1 Common protection flags**

| Flag         | Meaning         |
| ------------ | --------------- |
| `PROT_READ`  | Read allowed    |
| `PROT_WRITE` | Write allowed   |
| `PROT_EXEC`  | Execute allowed |
| `PROT_NONE`  | No access       |

### **8.2 How does Linux implement mprotect?**

Conceptually:

```plaintext
Application calls mprotect()
          |
          v
Kernel finds affected VMA
          |
          v
Updates VMA permissions
          |
          v
Updates page-table permissions
          |
          v
Performs required TLB maintenance
          |
          v
Returns to application
```

Remember from Chapter 03 that the TLB caches virtual-to-physical translations and relevant permissions.

When page-table permissions change, the kernel must perform the appropriate TLB maintenance so the CPU does not continue using stale permission information.

### **8.3 Example: making memory executable**

Suppose a program has a mapping that should be executable.

It may request:

```c
mprotect(buffer, 4096,
         PROT_READ | PROT_EXEC);
```

This allows reads and instruction execution, but not writes.

Operating systems often enforce policies that prevent writable and executable mappings at the same time, depending on architecture, configuration and security policy.

This is related to W^X (Write XOR Execute).

# **9. How does&#x20;**`mmap()`**&#x20;work internally in Linux?**

Now let's move from userspace APIs into kernel source code.

When userspace calls:

```c
mmap(...)
```

the request enters Linux through the system-call interface.

On ARM64, the syscall entry path is architecture-specific.

The memory-management implementation is mostly generic.

A simplified view:

```plaintext
Userspace mmap()
       |
       v
C library syscall wrapper
       |
       v
ARM64 syscall entry
       |
       v
Kernel mmap syscall implementation
       |
       v
Memory-management code
       |
       v
Create / configure VMA
       |
       v
Return userspace VA
```

Some relevant source files:

```plaintext
arch/arm64/kernel/entry.S
mm/mmap.c
mm/memory.c
include/linux/mm.h
include/linux/mm_types.h
```

In modern kernels, the syscall implementation may use an internal function such as `ksys_mmap_pgoff()` and related helpers. Exact names and internal organization vary by kernel version.

## **9.1 What happens to the VMA?**

Suppose the application requests:

```c
mmap(NULL, 8192,
     PROT_READ | PROT_WRITE,
     MAP_PRIVATE | MAP_ANONYMOUS,
     -1, 0);
```

Linux must:

1. Validate the arguments.
2. Validate protection and mapping flags.
3. Find a suitable virtual address range.
4. Create or configure a VMA.
5. Associate the VMA with its backing object, if any.
6. Set the relevant flags and permissions.
7. Return the chosen virtual address.

Conceptually:

```plaintext
mm_struct
    |
    +---- VMA 1
    |
    +---- VMA 2
    |
    +---- VMA 3
             |
             +-- start = 0x40000000
             +-- end   = 0x40002000
             +-- read/write
             +-- anonymous
```

The page tables may remain incomplete until the application accesses the pages.

# **10. What is the&#x20;**`.mmap`**&#x20;file operation?**

Now we reach the most important part for device-driver development.

Imagine you have a hardware device.

It has a buffer in memory, and you want userspace to access that buffer without copying the data back and forth through `read()` and `write()`.

A common mechanism is to implement the driver's `.mmap` file operation.

The `struct file_operations` structure contains:

```c
int (*mmap)(struct file *file,
            struct vm_area_struct *vma);
```

A simplified example:

```c
static const struct file_operations my_fops = {
    .owner = THIS_MODULE,
    .mmap  = my_mmap,
};
```

When an application calls:

```c
mmap(NULL, size, prot, flags, fd, 0);
```

on your device's file descriptor, Linux invokes the driver's `.mmap` callback.

### **10.1 Full driver mapping sequence**

```plaintext
Userspace application
          |
          | open("/dev/mydevice")
          v
    Device file descriptor
          |
          | mmap(fd)
          v
      Linux VFS
          |
          v
    Character device
          |
          v
   file_operations.mmap
          |
          v
      my_mmap()
          |
          v
  Validate requested mapping
          |
          v
  Establish userspace mapping
          |
          v
       Return to userspace
```

This is a major difference between an ordinary anonymous mapping and a device mapping.

With an ordinary anonymous mapping, the generic MM subsystem manages the anonymous memory.

With a device mapping, the driver participates in defining how the requested userspace range is backed.

# **11. Writing a character driver with&#x20;**`.mmap`

Let's write a simple educational example.

Our goal:

- Create a character device.
- Allocate a kernel buffer.
- Allow a userspace application to map that buffer.
- Let userspace read and write the mapped data.

We will use `vmalloc()` and `vmalloc_to_page()` with `vm_insert_page()` to map the allocated pages.

This example is intended for understanding the mapping mechanics, not as a production-ready shared-buffer driver.

## **11.1 Driver code**

```c

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/mm.h>
#include <linux/vmalloc.h>
#include <linux/mutex.h>

#define DEVICE_NAME "mmap_demo"
#define BUFFER_SIZE PAGE_SIZE

static dev_t dev_num;
static struct cdev mmap_cdev;
static struct class *mmap_class;
static struct device *mmap_device;

static char *kernel_buffer;
static DEFINE_MUTEX(buffer_lock);

/*
 * Userspace asks to map the device buffer.
 *
 * This callback runs in process context.
 * The VMA describes the requested userspace mapping.
 */
static int mmap_demo_mmap(struct file *file,
                          struct vm_area_struct *vma)
{
    unsigned long requested_size;
    unsigned long offset;
    struct page *page;
    int ret;

    requested_size = vma->vm_end - vma->vm_start;
    offset = vma->vm_pgoff << PAGE_SHIFT;

    /*
     * Validate the requested size and offset.
     * This demo exposes exactly one page at offset zero.
     */
    if (offset != 0 || requested_size != BUFFER_SIZE)
        return -EINVAL;

    /*
     * Reject executable mappings.
     * A real driver should define an explicit protection policy.
     */
    if (vma->vm_flags & VM_EXEC)
        return -EPERM;

    /*
     * This example uses a vmalloc-backed buffer.
     * Obtain the struct page corresponding to its first page.
     */
    page = vmalloc_to_page(kernel_buffer);
    if (!page)
        return -EFAULT;

    /*
     * Map the page into the userspace VMA.
     */
    ret = vm_insert_page(vma, vma->vm_start, page);
    if (ret)
        return ret;

    /*
     * Mark mapping as non-expandable/non-dumpable as appropriate
     * for this educational example.
     *
     * VMA flag modification interfaces vary across kernel versions.
     * Production drivers should use the APIs supported by their tree.
     */

    return 0;
}

static const struct file_operations mmap_demo_fops = {
    .owner = THIS_MODULE,
    .mmap  = mmap_demo_mmap,
};

static int __init mmap_demo_init(void)
{
    int ret;

    /*
     * Allocate one page of virtually contiguous kernel memory.
     */
    kernel_buffer = vmalloc(BUFFER_SIZE);
    if (!kernel_buffer)
        return -ENOMEM;

    memset(kernel_buffer, 0, BUFFER_SIZE);

    /*
     * Put a known initial string into the shared buffer.
     */
    snprintf(kernel_buffer, BUFFER_SIZE,
             "Hello from Linux kernel!");

    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret)
        goto err_vfree;

    cdev_init(&mmap_cdev, &mmap_demo_fops);
    mmap_cdev.owner = THIS_MODULE;

    ret = cdev_add(&mmap_cdev, dev_num, 1);
    if (ret)
        goto err_unregister;

    mmap_class = class_create(DEVICE_NAME);
    if (IS_ERR(mmap_class)) {
        ret = PTR_ERR(mmap_class);
        goto err_cdev;
    }

    mmap_device = device_create(mmap_class, NULL,
                                dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(mmap_device)) {
        ret = PTR_ERR(mmap_device);
        goto err_class;
    }

    pr_info("mmap_demo: created /dev/%s\n", DEVICE_NAME);

    return 0;

err_class:
    class_destroy(mmap_class);

err_cdev:
    cdev_del(&mmap_cdev);

err_unregister:
    unregister_chrdev_region(dev_num, 1);

err_vfree:
    vfree(kernel_buffer);

    return ret;
}

static void __exit mmap_demo_exit(void)
{
    device_destroy(mmap_class, dev_num);
    class_destroy(mmap_class);

    cdev_del(&mmap_cdev);
    unregister_chrdev_region(dev_num, 1);

    vfree(kernel_buffer);

    pr_info("mmap_demo: unloaded\n");
}

module_init(mmap_demo_init);
module_exit(mmap_demo_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Educational Linux mmap driver");
MODULE_AUTHOR("Linux MM learning example");

```

### **11.2 Important technical notes about this example**

There are several things to understand before treating this as a production driver:

1. `vmalloc_to_page()` obtains the page backing a vmalloc virtual address. The example maps only one page.
2. `vm_insert_page()` inserts that page into the userspace VMA.
3. A production driver must define mapping lifetime rules so that the backing page cannot be freed while userspace still has it mapped.
4. The driver should define a proper access policy, including whether the mapping is writable, readable or executable.
5. VMA operations may be needed to manage references and mapping lifetime.
6. The module must not be unloaded while mappings or open file references can still execute its callbacks.
7. The example's buffer is shared with userspace. Kernel and userspace concurrent access needs suitable synchronization.
8. The code uses the `class_create()` form found in newer kernels; older BSP kernel versions may require a different signature.
9. VMA flags and helper interfaces have changed across kernel releases. Use the APIs available in your target source tree.

For a real device, especially one that exposes DMA memory, prefer the device's DMA allocation and mapping APIs rather than treating an ordinary `vmalloc()` buffer as a general DMA buffer.

# **12. What is&#x20;**`remap_pfn_range()`**?**

Now let's understand another important mapping API.

You will often encounter:

```c
remap_pfn_range()
```

It is used to establish mappings based on physical page frame numbers.

A simplified signature is:

```c
int remap_pfn_range(struct vm_area_struct *vma,
                    unsigned long addr,
                    unsigned long pfn,
                    unsigned long size,
                    pgprot_t prot);
```

The exact declaration should be checked in your kernel's headers.

### **12.1 What is a PFN?**

PFN means Page Frame Number.

For a system using 4 KB pages:

\\[ PFN = \frac{\text{Physical Address}}{4096} \\]

Suppose the physical address is:

```plaintext
0x80000000
```

Then:

```plaintext
PFN = 0x80000000 / 0x1000
    = 0x80000
```

`remap_pfn_range()` maps the specified physical page frames into a userspace VMA.

### **12.2 Conceptual mapping**

```plaintext
Physical address range
          |
          v
       PFN range
          |
          v
   remap_pfn_range()
          |
          v
 Userspace page tables
          |
          v
 Userspace virtual address
```

### **12.3 When is it used?**

It can be useful for mapping:

- Certain device-memory regions.
- Reserved physical memory.
- Memory regions for which the driver has an appropriate PFN mapping mechanism.

However, it is not a universal way to map arbitrary kernel memory into userspace.

In particular:

- It is not a replacement for the DMA API.
- It does not make arbitrary physical RAM safe to expose.
- It does not automatically solve memory lifetime or cache-coherency issues.
- Device memory requires appropriate memory attributes and architecture-specific considerations.

# **13. What is&#x20;**`vm_insert_page()`**?**

You saw this in our driver example.

The function is useful when a driver wants to insert a specific `struct page` into a userspace VMA.

Conceptually:

```c
vm_insert_page(vma, user_address, page);
```

The relationship becomes:

```plaintext
Kernel struct page
        |
        v
Physical page frame
        |
        v
Userspace PTE
        |
        v
Userspace virtual address
```

This is useful when the backing memory is represented by individual pages.

It is different from `remap_pfn_range()`, which operates using PFNs for a specified range.

The exact restrictions and usage requirements must be checked for your kernel version and mapping type.

# **14. Mapping DMA buffers into userspace**

Now let's connect memory mapping to actual hardware drivers.

Suppose you are writing a camera, display, USB or multimedia driver.

A device transfers data using DMA.

The kernel allocates a buffer for the device.

You want userspace to access the same buffer.

How can this be done?

A typical coherent DMA allocation looks like:

```c
void *cpu_addr;
dma_addr_t dma_addr;

cpu_addr = dma_alloc_coherent(dev,
                              size,
                              &dma_addr,
                              GFP_KERNEL);

if (!cpu_addr)
    return -ENOMEM;
```

There are two different addresses here:

| Address    | Used by             |
| ---------- | ------------------- |
| `cpu_addr` | CPU/kernel          |
| `dma_addr` | Device's DMA engine |

Do not confuse these addresses.

### **14.1 How can userspace map it?**

The DMA API provides:

```c
dma_mmap_coherent()
```

A driver can use this inside its `.mmap` callback.

Conceptual example:

```c
static int my_dma_mmap(struct file *file,
                       struct vm_area_struct *vma)
{
    struct my_device *mydev = file->private_data;

    return dma_mmap_coherent(mydev->dev,
                             vma,
                             mydev->cpu_addr,
                             mydev->dma_addr,
                             mydev->buffer_size);
}
```

This is a schematic example. The device pointer, buffer ownership, offset validation, size validation and lifetime management must be implemented correctly for the actual driver.

### **14.2 Full DMA mapping picture**

**CPU, DMA device and userspace share a buffer**

**Userspace**

Virtual address

**Hardware device**

DMA address

**DMA buffer**

Backing memory managed by the DMA API

**Kernel driver**

Allocates, maps, manages ownership and synchronizes access.

The important point is that a DMA buffer can have different address representations for the CPU, device and userspace.

The DMA API handles the platform-specific mapping requirements.

### **14.3 What about streaming DMA?**

For streaming DMA mappings, such as:

```c
dma_map_single()
```

you must follow the DMA synchronization and ownership rules.

On non-coherent systems, the CPU and device may need explicit synchronization before each side accesses the buffer.

Do not assume that mapping a streaming DMA buffer into userspace is equivalent to mapping a coherent DMA allocation. Drivers often use DMA-BUF or subsystem-specific buffer-sharing mechanisms for more complex sharing workflows.

# **15. Mapping MMIO registers into userspace**

Another common BSP requirement is exposing hardware registers to userspace.

Suppose a device has registers at a physical address:

```plaintext
0x10000000
```

A driver may obtain an I/O mapping:

```c
void __iomem *regs;

regs = devm_ioremap_resource(dev, res);
```

Now the kernel can access device registers using MMIO accessors such as:

```c
readl(regs);
writel(value, regs);
```

Can userspace directly access these registers?

In some specialized designs, a driver can provide a controlled `.mmap` implementation for an appropriate device resource.

A common mechanism is `remap_pfn_range()` with the correct I/O memory protection attributes.

But this is not something to expose casually.

Why?

Because hardware registers can:

- Trigger device operations.
- Change device state.
- Have read-to-clear behavior.
- Require strict access widths.
- Have ordering requirements.
- Affect system security and stability.

A safer default is to expose controlled operations through `ioctl()`, `read()` and `write()` rather than exposing the entire register bank.

If a mapping is genuinely required, the driver must validate the resource, permissions, offsets, length, and memory attributes.

**Never let an untrusted userspace process map arbitrary physical addresses.**

# **16. Debugging memory mappings**

Now let's look at practical tools.

## **16.1&#x20;**`/proc/PID/maps`

This is one of the most useful Linux memory-mapping interfaces.

Run:

```bash
cat /proc/<PID>/maps
```

Example output:

```plaintext
40000000-40002000 rw-p 00000000 00:00 0
7f000000-7f004000 r--p 00000000 08:01 1234 /tmp/data.bin
7f100000-7f104000 rw-s 00000000 00:05 5678 /dev/mydevice
```

Let's understand the fields.

| Field         | Meaning                                   |
| ------------- | ----------------------------------------- |
| Address range | Start and end virtual addresses           |
| Permissions   | Read/write/execute/shared-private         |
| Offset        | Offset in mapped object                   |
| Device        | Device identifier                         |
| Inode         | File inode                                |
| Pathname      | File or device mapping name, if available |

Permissions:

```plaintext
r = Read
w = Write
x = Execute
p = Private
s = Shared
```

For example:

```plaintext
rw-p
```

means read/write private mapping.

## **16.2&#x20;**`/proc/PID/smaps`

Run:

```bash
cat /proc/<PID>/smaps
```

This provides more detailed information about each mapping, including:

- Size.
- RSS.
- PSS.
- Shared clean/dirty memory.
- Private clean/dirty memory.
- Anonymous memory.
- Swap usage.

Very useful when debugging memory usage.

## **16.3&#x20;**`/proc/PID/pagemap`

This interface exposes information about userspace virtual pages and their page-table-related state, subject to kernel permission restrictions.

It is useful for specialized memory investigations.

Be careful: it is not generally a simple unrestricted physical-address lookup.

## **16.4 Useful commands**

```bash
cat /proc/<PID>/maps
cat /proc/<PID>/smaps
cat /proc/<PID>/status
pmap -x <PID>
```

On Android:

```bash
adb shell cat /proc/<PID>/maps
adb shell cat /proc/<PID>/smaps
```

Access may depend on permissions and Android security policy.

# **17. Common mistakes in driver mmap implementations**

These are especially important.

### **Mistake 1: Not validating the requested mapping size**

A userspace application may request a larger mapping than the driver intended to expose.

Always validate:

```c
size = vma->vm_end - vma->vm_start;
```

And validate the requested offset.

### **Mistake 2: Exposing arbitrary physical memory**

Never blindly accept a userspace-supplied PFN and map it.

The driver must only expose an authorized memory region.

### **Mistake 3: Using the wrong cache attributes**

Incorrect memory attributes can cause:

- Stale data.
- Inconsistent reads.
- Corrupted device buffers.
- Hardware instability.

Use the appropriate DMA or I/O mapping API for the memory type.

### **Mistake 4: Freeing memory while it remains mapped**

Imagine:

```plaintext
Userspace maps buffer
       |
       v
Driver frees buffer
       |
       v
Userspace accesses old mapping
       |
       v
Invalid or unsafe access
```

This can cause serious bugs.

Your driver must manage the lifetime of the backing memory.

### **Mistake 5: Ignoring concurrent access**

The CPU and device may access the same buffer.

The kernel and userspace may also access it simultaneously.

You need a clear ownership and synchronization model.

### **Mistake 6: Treating virtual and physical addresses as interchangeable**

Remember:

```plaintext
Kernel virtual address != physical address != DMA address
```

This is one of the most important lessons in Linux BSP engineering.

# **18. Practical learning exercise**

Try this small experiment to observe `mmap()`, `mprotect()` and `munmap()`.

```c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void)
{
    size_t size = sysconf(_SC_PAGESIZE);

    char *buffer = mmap(NULL,
                        size,
                        PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS,
                        -1,
                        0);

    if (buffer == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    printf("Mapped address: %p\n", buffer);

    strcpy(buffer, "Linux memory mapping");

    printf("Before mprotect: %s\n", buffer);

    /*
     * Change mapping to read-only.
     */
    if (mprotect(buffer, size, PROT_READ) != 0) {
        perror("mprotect");
        munmap(buffer, size);
        return 1;
    }

    printf("After mprotect: %s\n", buffer);

    /*
     * Do not write here: it should cause SIGSEGV.
     *
     * buffer[0] = 'X';
     */

    if (munmap(buffer, size) != 0) {
        perror("munmap");
        return 1;
    }

    printf("Mapping removed successfully\n");

    return 0;
}

```

Compile:

```bash
gcc mmap_demo.c -o mmap_demo
```

Run:

```bash
./mmap_demo
```

Expected output resembles:

```plaintext
Mapped address: 0x...
Before mprotect: Linux memory mapping
After mprotect: Linux memory mapping
Mapping removed successfully
```

To experiment with the protection fault, uncomment:

```c
buffer[0] = 'X';
```

The application should receive `SIGSEGV` on a normal system with the expected protection enforcement.

# **19. Linux source-code map for Chapter 10**

When you are studying your ARM64 BSP kernel source, these files are worth bookmarking.

| Source file                | What to study                              |
| -------------------------- | ------------------------------------------ |
| `mm/mmap.c`                | VMA creation and mapping management        |
| `mm/memory.c`              | Page-table population and fault handling   |
| `mm/mprotect.c`            | Memory protection changes                  |
| `mm/mremap.c`              | Resizing and relocating mappings           |
| `mm/filemap.c`             | File-backed mappings and page cache        |
| `mm/vmalloc.c`             | Kernel virtual memory allocation           |
| `include/linux/mm.h`       | MM interfaces and helpers                  |
| `include/linux/mm_types.h` | `mm_struct`, `vm_area_struct`              |
| `include/linux/fs.h`       | File operations                            |
| `arch/arm64/mm/mmu.c`      | ARM64 memory mappings and page-table setup |
| `drivers/char/`            | Examples of character-device drivers       |

Useful searches:

```bash
grep -R "remap_pfn_range" drivers/
grep -R "vm_insert_page" drivers/
grep -R "dma_mmap_coherent" drivers/
grep -R "mmap =" drivers/
grep -R "vm_operations_struct" drivers/
```

For driver learning, look at real examples in the subsystem you are interested in, especially DRM, V4L2, and DMA-BUF-related code. These subsystems show how production drivers manage buffers, mappings and lifetimes.

# **20. Final summary — connect all the chapters**

Let's connect what we learned from Chapters 06 to 10.

**Linux memory-management journey**

1. **Chapter 06 — Physical page allocation**

   Buddy allocator provides physical pages.
2. **Chapter 07 — Kernel memory allocation**

   `kmalloc()`, `kzalloc()` and `vmalloc()` provide kernel memory allocation interfaces.
3. **Chapter 08 — Virtual memory and page tables**

   Linux maintains process address spaces, VMAs and page tables.
4. **Chapter 09 — Page faults**

   CPU detects missing or invalid translations; Linux resolves valid faults.
5. **Chapter 10 — Memory mapping**

   `mmap()` creates mappings, `mprotect()` changes permissions, and `munmap()` removes mappings.

The most important concepts to remember:

| API / concept         | Main purpose                                          |
| --------------------- | ----------------------------------------------------- |
| `mmap()`              | Create a userspace mapping                            |
| `munmap()`            | Remove a mapping                                      |
| `mprotect()`          | Change mapping permissions                            |
| `MAP_SHARED`          | Shared mapping semantics                              |
| `MAP_PRIVATE`         | Private COW mapping semantics                         |
| `.mmap`               | Device driver's mapping callback                      |
| `remap_pfn_range()`   | Map a PFN-based physical range                        |
| `vm_insert_page()`    | Insert a page into a VMA                              |
| `dma_mmap_coherent()` | Map an appropriate coherent DMA buffer into userspace |

## **Knowledge check — Chapter 10**

**Test your understanding**

0/8 answered

**1. What does mmap() return when successful?**

Physical address

Kernel pointer

Userspace virtual address

DMA address

**2. Does mmap() always allocate all physical pages immediately?**

Yes

No

**3. What is the main difference between MAP_SHARED and MAP_PRIVATE?**

MAP_PRIVATE is always read-only

MAP_SHARED allows shared modifications to be visible through shared mappings

MAP_SHARED cannot map files

They are identical

**4. Which API removes a mapping?**

mprotect()

munmap()

kmalloc()

ioremap()

**5. Which API changes mapping permissions?**

mprotect()

vfree()

alloc_pages()

copy_from_user()

**6. Which callback allows a character driver to implement device mmap?**

.read

&#x20;.write

.mmap

.release

**7. Which API is commonly used to map a coherent DMA allocation into userspace?**

dma_mmap_coherent()

kmalloc()

ioread32()

copy_to_user()

**8. Why must a driver manage the lifetime of mapped memory?**

Because userspace mappings can outlive the original syscall

Because mmap automatically frees all memory

Because every mapping is a DMA mapping

Because VMA has no permissions

Check answers

## **Next chapter**

Chapter 10 completed

# **Chapter 11 — Linux DMA: DMA API, IOMMU, Coherent and Streaming DMA**

This is where memory management connects directly to hardware devices.

We will cover:

1. What DMA is and why devices need it.
2. CPU physical address versus DMA address.
3. DMA controller and bus transactions.
4. `dma_alloc_coherent()`.
5. `dma_map_single()` and streaming DMA.
6. DMA synchronization and cache coherency.
7. IOMMU and IOVA translation.
8. Scatter-gather DMA.
9. DMA in ARM64 SoC systems.
10. A practical device-driver DMA example.

**The next important step in your BSP learning is understanding DMA.** It brings together the physical pages, kernel virtual memory, device addresses, IOMMU and hardware data transfers that we have studied across these chapters.
