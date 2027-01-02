# **Chapter 06 — Linux Physical Page Allocation and Buddy Allocator**

In this chapter, we'll understand how Linux allocates and frees physical memory pages after boot-time memory initialization.

This is one of the most important topics for a Linux kernel/BSP engineer. It helps you understand what happens internally when a driver calls `alloc_pages()`, why allocations sometimes fail, how memory fragmentation happens, and how Linux manages free physical RAM.

By the end, you should be able to trace:

```plaintext
Device driver
     |
     | alloc_pages(GFP_KERNEL, order)
     v
Linux page allocator
     |
     v
Buddy allocator
     |
     v
Free page block selected
     |
     v
struct page returned
     |
     v
Driver uses allocated memory
```

## **1. First understand what Linux allocates**

Imagine your ARM64 board has 4 GB of RAM.

The kernel cannot manage this memory as one enormous block. It divides physical memory into small units called **pages**.

On a common ARM64 Linux configuration using a 4 KB page size:

\\[ \text{PAGE\\\_SIZE}=4096\text{ bytes} \\]

The number of pages in 4 GB is:

\\[ \frac{4 \times 1024^3}{4096}=1,048,576 \\]

So Linux has approximately 1 million physical pages to manage, assuming the entire 4 GB is represented as managed RAM.

[Virtual Memory & Demand Paging in Operating Systems.pptx](https://images.openai.com/static-rsc-4/pxxUzLDT7tDjO3pbccMNQQ3u4nZsNROB41OXfHuJr3zFcTjJrmNvJnjOnX0P2P7r_9vLeAbWMZRvDbNi4ZBj6WgwNOZhAD9kncKZyim7C3IdGhgSRImiA9zMWLpobByCz_XOBdjLmnojh-8xoX5uxLpw0jWH9HDoGR3ItKLedYk?purpose=inline)

[slideshare.net](https://www.slideshare.net/slideshow/virtual-memory-demand-paging-in-operating-systems-pptx/270290306?utm_source=chatgpt.com)

Each page is a unit of physical memory management.

Linux tracks managed physical page frames using a data structure called:

```c
struct page
```

Let's understand this before studying the allocator.

## **2. What is PFN?**

PFN means **Page Frame Number**.

It is the index of a physical page frame in physical memory.

Suppose:

```plaintext
Physical RAM starts at 0x80000000
Page size = 4096 bytes
```

For a physical address inside this RAM, the PFN is conceptually:

\\[ PFN = \frac{\text{Physical Address}}{\text{PAGE\\\_SIZE}} \\]

For example, for physical address `0x80001000`:

```plaintext
PFN = 0x80001000 / 0x1000
    = 0x80001
```

For the page containing physical address `0x80001234`, the PFN is also `0x80001`.

The physical address can be reconstructed from the PFN and offset:

\\[ \text{Physical Address}=(PFN \times PAGE\\\_SIZE)+offset \\]

**Physical address breakdown**

**PFN**

Page frame

**Offset**

Within page

With a 4 KB page size, the offset occupies 12 bits and the PFN is the remaining higher address bits.

Linux has helper macros for this:

```c
#define PAGE_SHIFT 12
#define PAGE_SIZE  (1UL << PAGE_SHIFT)
```

Conceptually, Linux can convert a physical address to a PFN with:

```c
pfn = phys_addr >> PAGE_SHIFT;
```

And a PFN to a physical address with:

```c
phys_addr = pfn << PAGE_SHIFT;
```

Actual kernel code uses architecture-aware types and helpers such as `PHYS_PFN()` and `PFN_PHYS()` where appropriate.

## **3. What is&#x20;**`struct page`**?**

This is a very important Linux kernel data structure.

Linux maintains metadata for each managed physical page frame.

A simplified representation:

```c
struct page {
    unsigned long flags;

    struct address_space *mapping;

    unsigned long private;

    atomic_t _refcount;

    ...
};
```

This is only a teaching illustration, not the exact current structure. The real structure uses unions and additional fields to support many page-management use cases.

What does it represent?

Imagine this physical page:

```plaintext
Physical address: 0x80001000
PFN:              0x80001
```

Linux has corresponding page metadata:

```plaintext
PFN 0x80001
     |
     v
struct page
     |
     +---- flags
     |
     +---- reference count
     |
     +---- mapping information
     |
     +---- other page state
```

**Important:** `struct page` does not contain the 4 KB page data itself. It describes the page.

The page contents are stored at the corresponding physical memory location.

### **3.1 How does Linux find a&#x20;**`struct page`**?**

Linux uses a memory-model-specific mapping from PFNs to page descriptors.

A common configuration uses the `SPARSEMEM` memory model.

You will encounter helpers such as:

```c
pfn_to_page(pfn);
page_to_pfn(page);
```

Example:

```c
struct page *page;
unsigned long pfn = 0x80001;

page = pfn_to_page(pfn);
```

This is illustrative: the PFN must correspond to a valid managed page in the system. Not every physical address has a valid `struct page`, especially MMIO addresses and holes in the physical address map.

### **3.2 Source code to study**

```plaintext
include/linux/mm_types.h
include/linux/mm.h
include/linux/mmzone.h
include/linux/page-flags.h
```

Useful searches:

```bash
grep -n "struct page {" include/linux/mm_types.h
grep -R -n "pfn_to_page" include/linux
grep -R -n "page_to_pfn" include/linux
```

## **4. What is the buddy allocator?**

The **buddy allocator** is Linux's main physical page-frame allocator.

Its job is to:

- Find free physical pages.
- Allocate one or more physically contiguous pages.
- Free pages when they are no longer needed.
- Merge neighbouring free blocks to create larger blocks.
- Reduce external fragmentation where possible.

The implementation is mainly in:

```plaintext
mm/page_alloc.c
```

### **4.1 Why is it called a buddy allocator?**

Imagine Linux has a free block containing 8 pages.

A driver requests 2 physically contiguous pages.

The allocator can split the larger block:

**Starting free block — 8 pages**

0

1

2

3

4

5

6

7

Split 8 into 4 + 4, then split one 4 into 2 + 2

**After allocation — 2 pages allocated**

0

1

2

3

4

5

6

7

Allocated

Free

The allocator splits blocks into equal-sized halves until it gets a block of the requested order.

When blocks are freed, it checks whether the corresponding buddy is also free. If so, the two can merge into a larger block.

This splitting and merging is the central idea behind the buddy allocator.

## **5. What is an allocation order?**

The buddy allocator uses an integer called **order** to describe the size of a block.

The block size is:

\\[ \text{Number of pages}=2^{order} \\]

Assume the base page size is 4 KB.

| Order | Pages | Total memory |
| ----- | ----- | ------------ |
| 0     | 1     | 4 KB         |
| 1     | 2     | 8 KB         |
| 2     | 4     | 16 KB        |
| 3     | 8     | 32 KB        |
| 4     | 16    | 64 KB        |
| 5     | 32    | 128 KB       |
| 6     | 64    | 256 KB       |
| 7     | 128   | 512 KB       |
| 8     | 256   | 1 MB         |
| 9     | 512   | 2 MB         |
| 10    | 1024  | 4 MB         |

Notice:

```c
alloc_pages(GFP_KERNEL, 0);
```

Requests one page.

```c
alloc_pages(GFP_KERNEL, 1);
```

Requests two physically contiguous pages.

```c
alloc_pages(GFP_KERNEL, 2);
```

Requests four physically contiguous pages.

And:

```c
alloc_pages(GFP_KERNEL, 3);
```

Requests eight physically contiguous pages.

**Important:** A higher-order allocation requires one contiguous physical block. It is not enough to have the same total number of free pages scattered throughout RAM.

### **5.1 Calculate allocation size**

Suppose you want 16 pages.

\\[ 16=2^4 \\]

Therefore:

```c
alloc_pages(GFP_KERNEL, 4);
```

requests 16 contiguous pages.

The size is:

\\[ 16 \times 4096=65536\text{ bytes} \\]

That is 64 KB.

For an arbitrary number of pages, use an order large enough to contain the requested count. For example, a request for 10 pages needs an order-4 block of 16 pages if using this API. The extra pages belong to the allocation and must be accounted for.

## **6. How does Linux organize free pages?**

Now let's look inside the buddy allocator.

Linux maintains free lists associated with memory zones and allocation orders.

A simplified conceptual structure looks like this:

```c
struct free_area {
    struct list_head free_list[MIGRATE_TYPES];
    unsigned long nr_free;
};
```

And a zone has an array of free areas, conceptually:

```c
struct zone {
    struct free_area free_area[MAX_ORDER];
    ...
};
```

The exact structure and order definitions vary with kernel version.

The idea is that each order has a list of free blocks of that size.

For example:

**Simplified buddy free lists**

**Order 0**

1 page/block

Free

Free

Free

Free

**Order 1**

2 pages/block

Free

Free

Free

**Order 2**

4 pages/block

Free

Free

**Order 3**

8 pages/block

Free

Illustrative only: real lists are maintained per zone and migration type, and can contain many more blocks.

When Linux wants an order-2 allocation, it first looks for a free block of order 2 in the appropriate zone.

If one is unavailable, it can look for a larger block and split it.

For example:

```plaintext
Need order 2 (4 pages)

Order 2: no free blocks
Order 3: one free block (8 pages)
            |
            v
         Split it
          /    \
      Order 2  Order 2
      4 pages  4 pages
      allocated free
```

This is how the buddy allocator can satisfy a smaller allocation from a larger free block.

## **7. How does the buddy allocator find the buddy?**

This is a key technical detail.

For a given page frame number and allocation order, the buddy PFN can be calculated conceptually as:

\\[ Buddy\ PFN = PFN \oplus (1 \ll order) \\]

Here, `^` in C is the bitwise XOR operator.

For example, suppose:

```plaintext
PFN   = 0x1000
Order = 2
```

Then:

```plaintext
Buddy PFN = 0x1000 ^ (1 << 2)
           = 0x1000 ^ 0x4
           = 0x1004
```

The two blocks are each four pages long.

Why does XOR work?

For an order-2 block, the allocator treats physical page frames in groups of four. The fourth-order bit in the relative block numbering determines which half of an eight-page pair a block belongs to. Flipping that bit identifies its buddy.

A conceptual example:

```plaintext
8-page region:

PFN 0x1000 - 0x1003 | PFN 0x1004 - 0x1007
       Block A       |       Block B
                     ^
                 Buddy pair
```

The allocator also checks whether the candidate buddy is actually free, belongs to the appropriate zone, and is compatible for merging. The XOR calculation alone does not mean that two blocks can always be merged.

**A useful nuance:** The calculation is based on the PFN numbering and block alignment used by the allocator; it is not a search through arbitrary adjacent pages.

## **8. What happens internally when&#x20;**`alloc_pages()`**&#x20;is called?**

Now let's trace a real kernel API.

```c
struct page *page;

page = alloc_pages(GFP_KERNEL, 2);
```

This asks Linux for four physically contiguous pages.

The broad call path is:

```plaintext
Driver
  |
  v
alloc_pages(GFP_KERNEL, 2)
  |
  v
Page allocator API
  |
  v
__alloc_pages()
  |
  v
get_page_from_freelist()
  |
  v
Find suitable zone and free block
  |
  v
Buddy allocator
  |
  v
Split larger block if necessary
  |
  v
Return struct page *
```

The exact internal functions and call path can change between kernel versions and allocation paths. This is the conceptual route to understand.

### **8.1 What does&#x20;**`GFP_KERNEL`**&#x20;mean?**

You might be wondering what the first argument represents.

It is a set of allocation flags called **GFP flags** — Get Free Pages flags.

These flags tell the memory allocator what conditions are allowed while trying to satisfy the request.

For example:

```c
alloc_pages(GFP_KERNEL, 2);
```

means:

- Allocate four contiguous physical pages.
- The caller is in a context where sleeping is permitted.
- The allocator may perform operations such as reclaiming memory or waiting, where appropriate.

Let's compare common GFP flags:

| Flag         | Meaning                                                 |
| ------------ | ------------------------------------------------------- |
| `GFP_KERNEL` | Normal kernel allocation; may sleep                     |
| `GFP_ATOMIC` | Allocation in a context that cannot sleep               |
| `GFP_NOWAIT` | Do not enter direct reclaim or sleep waiting for memory |
| `GFP_NOIO`   | Restrict reclaim from initiating I/O                    |
| `GFP_NOFS`   | Restrict reclaim from entering filesystem operations    |
| `GFP_DMA`    | Request memory from the DMA zone, where applicable      |

These flags are not interchangeable.

For example, don't use `GFP_KERNEL` inside a hard IRQ handler because that context cannot sleep.

### **8.2 Why does Linux need GFP flags?**

Imagine a driver is running inside an interrupt handler.

It wants memory.

But it cannot safely:

- Sleep.
- Wait for reclaim.
- Block until memory becomes available.

So it needs an allocation request with constraints suitable for atomic context.

For example:

```c
page = alloc_pages(GFP_ATOMIC, 0);
```

This attempts an allocation without sleeping.

However, `GFP_ATOMIC` does not guarantee success. The allocation can still fail.

A practical rule:

- Process context, sleep permitted: often `GFP_KERNEL`.
- Hard IRQ or other atomic context: use an appropriate non-sleeping strategy, often `GFP_ATOMIC`, or preallocate memory.

In interrupt-heavy drivers, preallocating buffers in process context is often a better design than repeatedly allocating memory inside an interrupt handler.

## **9. What does&#x20;**`alloc_pages()`**&#x20;return?**

It returns a pointer to `struct page`, not a normal virtual address.

Example:

```c
struct page *page;

page = alloc_pages(GFP_KERNEL, 0);

if (!page)
    return -ENOMEM;
```

So how do you access the actual page contents?

Linux provides:

```c
void *addr = page_address(page);
```

For a normal low-memory page with a valid kernel direct mapping, this can provide a kernel virtual address.

Another common helper is:

```c
void *addr = __va(PFN_PHYS(page_to_pfn(page)));
```

But do not use this as a universal conversion. `__va()` is architecture-specific and is not valid for arbitrary physical addresses or every page.

For a typical allocated page that has a direct kernel mapping, `page_address()` is the more natural helper.

Example:

```c
struct page *page;
void *addr;

page = alloc_pages(GFP_KERNEL, 0);

if (!page)
    return -ENOMEM;

addr = page_address(page);

if (!addr) {
    __free_pages(page, 0);
    return -ENOMEM;
}

memset(addr, 0, PAGE_SIZE);
```

This initializes the page contents to zero.

For highmem configurations, a page may not have a permanent kernel virtual mapping. Such pages require appropriate mapping helpers such as `kmap_local_page()`. Highmem is generally not used in the usual ARM64 configuration, but understanding the distinction is useful when reading portable Linux code.

## **10. How does Linux free allocated pages?**

Suppose the driver no longer needs the memory.

It must release the allocation.

For an order-0 allocation:

```c
__free_pages(page, 0);
```

For an order-2 allocation:

```c
__free_pages(page, 2);
```

The order must match the allocation order.

The broad freeing path is:

```plaintext
Driver
  |
  v
__free_pages(page, order)
  |
  v
Buddy allocator free path
  |
  v
Find buddy
  |
  +---- Buddy allocated?
  |         |
  |         +---- Keep blocks separate
  |
  +---- Buddy free and mergeable?
            |
            v
         Merge blocks
            |
            v
       Add larger block
       to free list
```

### **10.1 Example: merging free pages**

Imagine these two blocks:

```plaintext
Block A: 4 pages
Block B: 4 pages
```

If they are buddies and both are free, Linux can merge them:

```plaintext
Before:

[ 4 pages ] [ 4 pages ]
     A            B

After:

[       8 pages       ]
```

Then the allocator may be able to merge the resulting 8-page block with its own free buddy, creating an even larger block.

This is how the buddy allocator attempts to keep larger blocks available.

**Important:** Freeing a page does not mean Linux immediately returns its physical memory to the hardware or to the bootloader. It makes the page available for reuse by the kernel's page allocator.

## **11. What is memory fragmentation?**

This is one of the reasons higher-order allocations can fail even when Linux reports plenty of free memory.

Let's understand two kinds of fragmentation.

### **11.1 External fragmentation**

Suppose RAM contains 16 pages.

Some pages are allocated and others are free:

**Example: free and allocated pages**

**F**

**A**

**F**

**A**

**F**

**A**

**F**

**A**

**F**

**A**

**F**

**A**

**F**

**A**

**F**

**A**

Free

Allocated

There are 8 free pages, but no two adjacent pages are free in this simplified example.

Now suppose a driver requests an order-1 allocation:

```c
alloc_pages(GFP_KERNEL, 1);
```

That request needs two physically contiguous pages.

There are eight free pages in total, but none form a suitable contiguous two-page block.

The allocation may fail.

This is external fragmentation.

### **11.2 Internal fragmentation**

Suppose you need 10 pages but request an order-4 allocation.

An order-4 block contains 16 pages.

```plaintext
Requested: 10 pages
Allocated: 16 pages
Unused within allocation: 6 pages
```

Those six pages are internal waste from the caller's perspective.

This is internal fragmentation.

**Engineering lesson:** Avoid unnecessarily large higher-order allocations.

If your driver needs an arbitrary-sized buffer, consider whether `kmalloc()`, `vmalloc()`, or a suitable page-based strategy is more appropriate.

## **12. What are migration types?**

When you inspect Linux's buddy allocator, you may see migration types.

For example:

```c
MIGRATE_UNMOVABLE
MIGRATE_MOVABLE
MIGRATE_RECLAIMABLE
MIGRATE_HIGHATOMIC
MIGRATE_CMA
```

These classify free pages according to the type of allocations they are intended to serve.

Why does Linux care?

Imagine Linux allocates many pages that cannot easily be moved. If those allocations are scattered through memory, they can make it difficult to create large contiguous free blocks later.

By organizing free pages by migration type, Linux can improve its ability to compact memory and satisfy larger allocations.

Some important examples:

| Migration type        | General purpose                                         |
| --------------------- | ------------------------------------------------------- |
| `MIGRATE_UNMOVABLE`   | Pages that generally cannot be migrated                 |
| `MIGRATE_MOVABLE`     | Pages that can be moved by the kernel                   |
| `MIGRATE_RECLAIMABLE` | Pages that can potentially be reclaimed                 |
| `MIGRATE_HIGHATOMIC`  | Special reserve for certain atomic allocations          |
| `MIGRATE_CMA`         | Pages associated with Contiguous Memory Allocator areas |

This is particularly relevant for embedded systems and multimedia hardware.

### **12.1 Why is CMA important for BSP engineers?**

Suppose an SoC has:

- Camera ISP
- Display controller
- Video decoder
- GPU
- Other DMA-capable devices

Some devices need large physically contiguous memory regions.

Normal allocations may become fragmented over time.

Linux provides **CMA — Contiguous Memory Allocator** to help obtain large contiguous physical regions when needed.

A board may describe a CMA region in its Device Tree:

```dts
reserved-memory {
    #address-cells = <2>;
    #size-cells = <2>;
    ranges;

    linux,cma {
        compatible = "shared-dma-pool";
        reusable;
        size = <0x0 0x10000000>;
        linux,cma-default;
    };
};
```

Here the requested CMA region size is 256 MB.

The CMA region is reserved for this purpose during boot, while allowing eligible pages to be used for movable allocations until a contiguous allocation is required.

Not every DMA device uses CMA. The DMA API, device constraints, and allocation type determine the appropriate mechanism.

For your BSP work, it is important to understand the relationship:

```plaintext
Device Tree
    |
    v
Reserved memory / CMA configuration
    |
    v
Linux CMA initialization
    |
    v
DMA-capable device requests memory
    |
    v
Suitable contiguous memory allocation
```

## **13. A practical driver example**

Let's write a small example that allocates and frees pages.

This is a simplified demonstration of page allocation, not a complete device driver.

```c
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/gfp.h>
#include <linux/string.h>

#define DEMO_ORDER 2

static int __init page_demo_init(void)
{
    struct page *page;
    void *addr;
    unsigned long nr_pages;

    /*
     * Order 2 means:
     *
     * 2^2 = 4 pages
     *
     * With 4 KB pages:
     * 4 * 4096 = 16 KB
     *
     * GFP_KERNEL means normal kernel allocation.
     * The caller must be in a sleepable context.
     */

    page = alloc_pages(GFP_KERNEL, DEMO_ORDER);

    if (!page) {
        pr_err("page_demo: allocation failed\n");
        return -ENOMEM;
    }

    nr_pages = 1UL << DEMO_ORDER;

    /*
     * Convert the first allocated page into a
     * kernel virtual address, if it has a direct mapping.
     */

    addr = page_address(page);

    if (!addr) {
        pr_err("page_demo: page has no direct mapping\n");
        __free_pages(page, DEMO_ORDER);
        return -ENOMEM;
    }

    /*
     * Initialize the complete allocated block.
     */

    memset(addr, 0, nr_pages * PAGE_SIZE);

    pr_info("page_demo: allocated %lu pages\n", nr_pages);
    pr_info("page_demo: physical address = %pa\n",
            &(phys_addr_t){ page_to_phys(page) });

    /*
     * Release the complete block using the same order.
     */

    __free_pages(page, DEMO_ORDER);

    pr_info("page_demo: pages freed\n");

    return 0;
}

static void __exit page_demo_exit(void)
{
    pr_info("page_demo: module unloaded\n");
}

module_init(page_demo_init);
module_exit(page_demo_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Linux buddy allocator demonstration");
```

### **13.1 Understand the important lines**

**Allocation:**

```c
page = alloc_pages(GFP_KERNEL, DEMO_ORDER);
```

Linux requests a block of four physically contiguous pages.

**Number of pages:**

```c
nr_pages = 1UL << DEMO_ORDER;
```

For order 2:

```plaintext
1 << 2 = 4 pages
```

**Convert page metadata to a virtual address:**

```c
addr = page_address(page);
```

**Initialize the allocated memory:**

```c
memset(addr, 0, nr_pages * PAGE_SIZE);
```

**Free the allocation:**

```c
__free_pages(page, DEMO_ORDER);
```

Notice that the order is the same as the original allocation.

### **13.2 Important driver warning: physical address is not DMA address**

Suppose your driver allocates a page and wants a USB controller, camera controller, or other DMA-capable hardware to access it.

Do not assume:

```c
dma_addr = page_to_phys(page);
```

is always correct.

The CPU physical address and the device DMA address can differ because of:

- IOMMU translation.
- DMA address limitations.
- Bus address translation.
- Platform-specific DMA configuration.

Use the Linux DMA API for device-visible memory mappings.

For example, for a single page:

```c
dma_addr_t dma_handle;
void *cpu_addr;

cpu_addr = dma_alloc_coherent(dev, PAGE_SIZE,
                              &dma_handle, GFP_KERNEL);

if (!cpu_addr)
    return -ENOMEM;

/* Give dma_handle to the device as its DMA address. */

/* Later */
dma_free_coherent(dev, PAGE_SIZE, cpu_addr, dma_handle);
```

This is a different allocation API from `alloc_pages()` and is the appropriate starting point for coherent DMA buffers.

For streaming DMA, use the relevant `dma_map_*()` and `dma_unmap_*()` APIs.

## **14. What happens when an allocation fails?**

Suppose you call:

```c
page = alloc_pages(GFP_KERNEL, 8);
```

That requests:

\\[ 2^8=256\text{ pages} \\]

With 4 KB pages:

\\[ 256 \times 4096=1\text{ MB} \\]

Linux must find a physically contiguous 1 MB block in a suitable zone.

It may try several mechanisms depending on GFP flags and allocation conditions:

1. Search the appropriate free lists.
2. Split a larger free block if available.
3. Perform eligible memory reclaim.
4. Attempt memory compaction where appropriate.
5. Retry according to the allocation policy.

If it still cannot satisfy the request, the allocation fails and returns `NULL`.

This explains why a system can have 100 MB of free RAM but still fail a request for a large physically contiguous allocation.

For driver development, avoid relying on large high-order allocations unless the hardware genuinely requires them.

## **15. How to inspect buddy allocator information on a running board**

Now let's connect this theory to real Linux commands.

### **Command 1 —&#x20;**`/proc/buddyinfo`

```bash
cat /proc/buddyinfo
```

This is one of the most useful commands for understanding the buddy allocator.

A simplified example:

```plaintext
Node 0, zone DMA32  120  80  40  20  10  5  2  1
Node 0, zone Normal 500 200 100  50  25 10  5  2
```

Each column represents a different allocation order, starting from order 0.

For example:

```plaintext
Order 0 = 120 free blocks of 1 page
Order 1 = 80 free blocks of 2 pages
Order 2 = 40 free blocks of 4 pages
```

The actual number of free pages represented by a row is:

\\[ \text{Free pages}=\sum\_{order=0}^{N} (\text{blocks at order}\times2^{order}) \\]

A system with many order-0 blocks but few high-order blocks may have difficulty satisfying large contiguous allocations.

### **Command 2 —&#x20;**`/proc/pagetypeinfo`

```bash
cat /proc/pagetypeinfo
```

This provides information about free pages categorized by migration type and order.

It is useful when investigating memory fragmentation and CMA-related behaviour.

### **Command 3 —&#x20;**`/proc/zoneinfo`

```bash
cat /proc/zoneinfo
```

This shows memory zone information, including free pages, watermarks and other allocator statistics.

### **Command 4 — Memory overview**

```bash
free -h
cat /proc/meminfo
```

Remember that `MemFree` is not the same as `MemAvailable`, and neither tells you whether a particular high-order contiguous allocation can succeed.

## **16. Important kernel source files**

Keep these files handy when studying the buddy allocator:

| File                       | What to understand                    |
| -------------------------- | ------------------------------------- |
| `mm/page_alloc.c`          | Main buddy allocator implementation   |
| `include/linux/mm.h`       | Page allocation interfaces            |
| `include/linux/mm_types.h` | `struct page` and memory structures   |
| `include/linux/mmzone.h`   | Zones, free areas and migration types |
| `include/linux/gfp.h`      | GFP allocation flags                  |
| `mm/compaction.c`          | Memory compaction                     |
| `mm/cma.c`                 | Contiguous Memory Allocator           |
| `mm/page_isolation.c`      | Page isolation mechanisms             |

Try these searches in your kernel source:

```bash
grep -n "struct free_area" include/linux/mmzone.h

grep -n "get_page_from_freelist" mm/page_alloc.c

grep -n "rmqueue" mm/page_alloc.c

grep -n "expand" mm/page_alloc.c

grep -n "__free_pages" mm/page_alloc.c

grep -n "buddy_merge" mm/page_alloc.c
```

A useful study exercise is to follow the allocation path from `alloc_pages()` into `__alloc_pages()` and then into the free-list selection and splitting code.

Don't try to understand the entire `page_alloc.c` file at once. Start with one allocation and trace the functions it calls.

## **17. Chapter 06 knowledge check**

Try these six questions.

**Test your understanding**

0 / 6 answered

**1. What does PFN mean?**

Physical File Number

Page Frame Number

Process Frame Node

Page Function Name

**2. What does order 3 allocate?**

3 pages

6 pages

8 pages

16 pages

**3. What does alloc_pages() return?**

A struct page pointer

A DMA address

A userspace pointer

A device-tree node

**4. Why can a higher-order allocation fail when free RAM is available?**

Because RAM is read-only

Because free pages may not be physically contiguous

Because PFNs cannot be calculated

Because struct page is unavailable

**5. Which flag is normally suitable for allocation in a sleepable process context?**

GFP_KERNEL

GFP_ATOMIC

IRQ_DISABLE

PAGE_FREE

**6. Which interface should a driver use to obtain a coherent DMA buffer?**

page_to_phys()

virt_to_phys()

dma_alloc_coherent()

memblock_alloc()

Check answers

## **18. What comes next?**

Chapter 06 completed

# **Chapter 07 — Linux Kernel Memory Allocation: kmalloc, kzalloc and vmalloc**

We will investigate the allocation APIs that kernel and BSP engineers use regularly.

Topics:

1. What happens internally when you call `kmalloc()`?
2. SLUB allocator architecture.
3. `kmalloc()` versus `kzalloc()`.
4. `kmalloc()` versus `vmalloc()`.
5. Physical versus virtual contiguity.
6. GFP flags in practical driver development.
7. Allocation and freeing in a real driver.
8. Common memory allocation bugs and debugging.

**One concept I want you to remember from this chapter:**

When a driver calls:

```c
alloc_pages(GFP_KERNEL, 2);
```

Linux is not simply giving the driver 16 KB of arbitrary RAM. It is requesting four **physically contiguous page frames**, managed by the buddy allocator.

That distinction is fundamental to understanding Linux memory management and DMA-capable hardware.
