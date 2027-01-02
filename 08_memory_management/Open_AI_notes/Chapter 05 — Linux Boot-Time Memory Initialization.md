# **Chapter 05 — Linux Boot-Time Memory Initialization**

In this chapter, we will understand **how Linux discovers physical RAM, reserves memory for important components, creates its initial memory mappings, and finally prepares the buddy allocator to manage memory during normal operation.**

This is an important chapter for an ARM64 Linux kernel/BSP engineer because memory initialization is one of the first things that happens when your kernel boots. It also helps you understand why a kernel may fail to boot even when the hardware has working DDR.

## **1. Where does this chapter fit?**

Let's connect the previous chapters:

| Chapter | What we learned                              |
| ------- | -------------------------------------------- |
| 01      | Computer memory architecture                 |
| 02      | How CPU accesses memory                      |
| 03      | ARM memory architecture                      |
| 04      | Linux memory architecture                    |
| **05**  | **How Linux initializes memory during boot** |

In Chapter 04, we learned about `struct page`, `mm_struct`, page tables, `kmalloc()`, `vmalloc()`, and the buddy allocator.

Now we will answer an important question:

**When the Linux kernel first starts, who creates and initializes all these memory-management structures?**

The answer is the kernel's early memory initialization code.

## **2. Complete boot-time memory initialization flow**

First, look at the big picture.

## **ARM64 Linux boot sequence**

1. **Power ON**

   SoC starts executing its boot ROM.
2. **Boot ROM**

   Performs the initial boot process and loads or transfers control to the next boot stage.
3. **Bootloader / firmware**

   Initializes DRAM, prepares the device tree (DTB), loads the Linux kernel and passes boot information.
4. **Linux kernel entry (**`head.S`**)**

   ARM64 assembly entry code establishes the conditions needed to start the kernel.
5. **Early CPU and MMU initialization**

   Kernel establishes early page tables and enables or transitions into the required virtual memory environment.
6. **Device Tree parsing and memory discovery**

   Kernel discovers RAM regions and hardware-reserved regions.
7. **memblock initialization**

   Kernel maintains a description of available physical memory and reserves areas needed during early boot.
8. **Physical memory initialization**

   Kernel prepares page metadata and initializes memory zones and free-page management.
9. **Buddy allocator becomes available**

   Normal kernel memory allocation can proceed.

One important distinction: this is a conceptual sequence. Some operations overlap or happen in a different order across kernel versions and configurations. In particular, ARM64 establishes some early mappings before all normal device-tree and memory-management initialization is complete.

## **3. Before Linux starts: who initializes DDR?**

Before Linux can use RAM, the physical DRAM hardware must be initialized.

Consider an ARM64 SoC board with 4 GB of DDR.

[\[오픈엣지테크놀로지\] 기업분석 보고서 :: 경제적 자유로움](https://images.openai.com/static-rsc-4/wkvzmA6_sgBgHpskG_sjiftlt2DiPNM_8MQnhPz_8d5bL4WJdLS9ngCbIQbP5aTFc03i0TIDY0ZMp8EVP3VItGIgQizwuGE3iOwASnD5TkjZNz1mJj3AAKa9Ays6qiN3ODzOErPPTky7-B6AQR1h7TjdumM8uEu7bR6AKSOETSM?purpose=inline)

[up0604.tistory.com](https://up0604.tistory.com/29?utm_source=chatgpt.com)

The memory subsystem typically contains:

1. **DDR controller** — manages memory transactions, refresh, scheduling, and access to DRAM.
2. **DDR PHY** — provides the electrical interface between the controller and DRAM.
3. **DRAM chips** — physically store data.
4. **Clock, reset and power circuitry** — provide the required operating conditions.

At power-on, DRAM is not necessarily ready for normal CPU access. The boot firmware or bootloader performs the required initialization, often using board-specific timing and training parameters.

For example:

```plaintext
Power ON
   |
   v
Boot ROM
   |
   v
Bootloader / firmware
   |
   +---- Configure DDR controller
   |
   +---- Initialize DDR PHY
   |
   +---- Perform DDR training
   |
   v
DRAM becomes usable
   |
   v
Load Linux kernel into RAM
   |
   v
Start Linux
```

**Important:** Linux normally does not perform the initial DDR PHY training on a typical embedded board. That work is generally performed by earlier boot firmware. Linux receives RAM that is already initialized and usable.

The exact firmware stage varies by platform. For example, a system may use TF-A, U-Boot, vendor firmware, or a combination.

## **4. How does Linux know how much RAM is available?**

This is where the **Device Tree (DT)** becomes important.

The bootloader passes a Device Tree Blob (DTB) to the kernel. The DTB describes the hardware present on the board, including memory regions.

A simplified device tree might look like this:

```dts
/dts-v1/;

/ {
    #address-cells = <2>;
    #size-cells = <2>;

    memory@80000000 {
        device_type = "memory";
        reg = <0x0 0x80000000 0x0 0x100000000>;
    };
};
```

Let's understand the `reg` property:

```dts
reg = <0x0 0x80000000 0x0 0x100000000>;
```

Because both address-cells and size-cells are 2:

| Values            | Meaning                   |
| ----------------- | ------------------------- |
| `0x0 0x80000000`  | Starting physical address |
| `0x0 0x100000000` | Memory size               |

Therefore:

- RAM start = `0x80000000`
- RAM size = `0x100000000` = 4 GB
- RAM end (exclusive) = `0x180000000`

Conceptually:

**Physical RAM map**

**4 GB DRAM**

# **0x80000000**

Start address

# **0x17FFFFFFF**

Last byte

Illustrative contiguous RAM region; real boards can have multiple banks or holes.

Linux uses this hardware description during early boot to learn which physical address ranges represent RAM.

### **4.1 What if some RAM is reserved?**

Suppose the board has 4 GB of RAM, but a region is reserved for a firmware component or a hardware subsystem.

The Device Tree can describe reserved memory:

```dts
reserved-memory {
    #address-cells = <2>;
    #size-cells = <2>;
    ranges;

    secure_region: secure@9f000000 {
        reg = <0x0 0x9f000000 0x0 0x01000000>;
        no-map;
    };
};
```

Here:

- Start address = `0x9f000000`
- Size = `0x01000000` = 16 MB
- `no-map` tells Linux not to include this region in its normal linear mapping.

This memory might be used by secure firmware or another hardware component.

Other reserved-memory properties include:

- `shared-dma-pool`
- `reusable`
- `no-map`

The exact meaning depends on the binding and how the relevant driver or subsystem uses the region.

**BSP engineer's responsibility:** Make sure the device tree describes the real board memory map correctly. An incorrect memory address or size can cause boot failures, corruption, or hardware conflicts.

## **5. What is memblock?**

Now we reach one of the most important concepts in boot-time memory initialization.



Key concept

`memblock` is Linux's early-boot physical memory manager.



At this point, Linux has not yet initialized the normal buddy allocator and slab allocator.

But the kernel already needs memory for things such as:

- Kernel data structures.
- Page tables.
- Device Tree data and related structures.
- Initrd or initramfs handling.
- Early boot allocations.
- Other reserved regions.

So, how can Linux allocate memory before its normal memory allocator is ready?

**It uses memblock.**

### **5.1 What does memblock maintain?**

At a high level, memblock tracks two important sets of physical address ranges:

1. `memory` — physical RAM regions known to the kernel.
2. `reserved` — regions that must not be handed out as ordinary free memory.

A simplified conceptual representation:

**Example: 4 GB physical RAM**

Physical address range: 0x80000000 to 0x17FFFFFFF

**Kernel image**

Reserved

**Normal usable RAM**

Available

**Secure region**

Reserved

Not to scale. The reserved ranges may be located anywhere within the physical RAM map.

Internally, memblock uses data structures such as:

```c
struct memblock {
    struct memblock_type memory;
    struct memblock_type reserved;
    ...
};
```

And each type contains a collection of regions:

```c
struct memblock_region {
    phys_addr_t base;
    phys_addr_t size;
    ...
};
```

The actual definitions include additional fields and can differ by kernel version.

### **5.2 How does memblock reserve memory?**

Imagine Linux discovers this RAM:

```plaintext
Start: 0x80000000
Size : 0x100000000
```

Then it needs to reserve a region for the kernel image.

Conceptually:

```c
memblock_reserve(kernel_start, kernel_size);
```

This tells memblock:

> Do not allocate this physical range for another early-boot purpose.

Similarly, a subsystem can reserve a range for another purpose.

The important point is that a reserved range is not necessarily permanently unusable. Some reservations are temporary and can be released later.

### **5.3 How does memblock allocate memory?**

An early kernel subsystem can request physical memory using interfaces such as:

```c
memblock_alloc(size, alignment);
```

For example:

```c
phys_addr_t addr;

addr = memblock_alloc(4096, 4096);
```

Conceptually, this requests one 4 KB aligned block of physical memory from an available memblock region.

The allocator finds a suitable free range and reserves the selected range so another early allocation does not reuse it.

Actual early-boot callers often use more specialized variants, including allocation with address limits or placement constraints.

### **5.4 memblock versus buddy allocator**

This difference is essential:

| Feature                | memblock                                    | Buddy allocator                     |
| ---------------------- | ------------------------------------------- | ----------------------------------- |
| Main purpose           | Early boot memory management                | Normal physical page allocation     |
| Available              | Very early in boot                          | After memory initialization         |
| Manages                | Physical memory ranges                      | Page frames                         |
| Typical use            | Reserve kernel image, allocate early tables | Allocate pages for kernel and users |
| Allocation granularity | Address ranges and requested alignment      | Orders of pages (powers of two)     |
| Main source            | `mm/memblock.c`                             | `mm/page_alloc.c`                   |

Think of memblock as the temporary memory manager that prepares the system for the normal memory manager.

## **6. How does the ARM64 kernel enter Linux?**

Now let's connect the bootloader to the ARM64 kernel.

The ARM64 Linux boot protocol expects the bootloader to prepare certain conditions before jumping to the kernel.

In the common boot protocol:

- The kernel image is placed at an appropriate physical address.
- The DTB is placed at a suitable physical address.
- The CPU enters at the kernel entry point in the required exception level and state.
- The primary CPU passes the physical address of the DTB in register `x0`.
- Registers `x1`, `x2`, and `x3` are zero.
- The MMU and caches must be in the state required by the boot protocol.

Simplified flow:

```plaintext
Bootloader
    |
    | Load kernel image
    | Load device tree blob
    |
    | x0 = physical address of DTB
    |
    v
ARM64 kernel entry
    |
    v
arch/arm64/kernel/head.S
```

The file to start reading is:

```plaintext
arch/arm64/kernel/head.S
```

This is assembly code because the kernel must establish low-level CPU state before it can safely execute the normal C initialization code.

## **7. Early page tables and MMU initialization**

Remember Chapter 03, where we discussed:

- TTBR0_EL1
- TTBR1_EL1
- TCR_EL1
- MAIR_EL1
- SCTLR_EL1

Now we will connect those registers to Linux boot.

When the kernel starts, it cannot immediately assume that its complete virtual memory system is ready.

It needs early page tables.

### **7.1 Why are early page tables needed?**

Suppose the kernel is loaded at a physical address:

```plaintext
Kernel physical address = 0x80080000
```

But the kernel normally executes using a virtual address in the kernel's high virtual address range.

The CPU needs a translation:

```plaintext
Kernel virtual address
          |
          v
       MMU
          |
          v
Kernel physical address
```

The early page tables provide the initial mappings needed for the kernel to continue booting.

### **7.2 What mappings are needed?**

At a conceptual level, the early mappings must allow the kernel to:

- Continue executing its startup code.
- Access the kernel image and required data.
- Access necessary early boot structures.
- Transition into the normal kernel virtual address layout.

The exact mappings and transition sequence are architecture- and kernel-version-dependent.

[Virtual Memory](https://images.openai.com/static-rsc-4/QaEJje-tSsWQuN32wfFKfH32EerNbINZo7ckH7oSKfTiF_e48F0IoR0TkKcpIdIpTvMAPfjInz8qVgvOAUqgE-WyxB5-Bfqjnp979ePz77PJ0ASRbghV_H1fhN59dOkaXt7YXk7OflxLbtDGtv2y8JN2-5RXnpr3Y2BUM8CiU-8?purpose=inline)

[tc.gts3.org](https://tc.gts3.org/cs3210/2020/spring/l/lec17/lec17.html?utm_source=chatgpt.com)

### **7.3 Where is this implemented?**

Important ARM64 source locations:

```plaintext
arch/arm64/kernel/head.S
arch/arm64/mm/mmu.c
arch/arm64/include/asm/pgtable.h
```

`head.S` contains the early assembly entry and page-table setup sequence.

`mmu.c` contains ARM64-specific memory mapping and MMU initialization logic.

`pgtable.h` contains architecture-specific page-table definitions and helpers.

One important thing to understand:

**The early page tables are not the same thing as the complete page tables for every process.**

They are part of getting the kernel's own virtual memory environment ready. Process address spaces are managed later through the normal Linux MM subsystem.

## **8. How does Linux prepare physical pages?**

We now reach the stage where Linux converts its knowledge of physical RAM into structures that the normal memory-management subsystem can use.

Remember `struct page` from Chapter 04?

Linux needs page metadata for the physical pages it manages.

For a system with 4 GB of RAM and a 4 KB page size:

\\[ \frac{4 \times 1024^3}{4096} = 1,048,576 \\]

That is approximately **1 million physical pages**.

Linux needs metadata to describe these page frames.

### **8.1 What happens to each physical page?**

Conceptually, Linux needs to determine:

- Is this page part of RAM?
- Is it reserved?
- Is it available for allocation?
- Which memory zone does it belong to?
- What is its current allocation state?

The `struct page` data structure provides metadata for each managed page frame.

For example:

```c
struct page {
    /* simplified: actual structure has many fields */
    unsigned long flags;
    ...
};
```

The actual `struct page` is much more complex. It is not a copy of the page's data; it is metadata about the physical page.

### **8.2 What are memory zones?**

Linux divides physical memory into zones to handle different allocation constraints.

On ARM64, depending on configuration and hardware, you may encounter zones such as:

| Zone          | Purpose                                                             |
| ------------- | ------------------------------------------------------------------- |
| `ZONE_DMA`    | Memory suitable for devices with restrictive DMA address limits     |
| `ZONE_DMA32`  | Memory addressable by devices limited to a 32-bit DMA address space |
| `ZONE_NORMAL` | Normal directly mapped memory                                       |

Not every ARM64 system uses all these zones. The zones depend on the architecture configuration and DMA addressability requirements.

Why do zones exist?

Imagine a device that can perform DMA only to addresses below 4 GB.

If Linux gives that device a buffer at a physical address above its DMA limit, the device may not be able to access it.

The kernel therefore needs memory allocation mechanisms that respect device addressability constraints. In modern drivers, use the DMA API rather than assuming that a particular zone or physical address is suitable.

## **9. How does the buddy allocator become active?**

Now we can connect the early memory manager to the normal memory manager.

The buddy allocator is the main allocator for physical page frames.

Its implementation is primarily in:

```plaintext
mm/page_alloc.c
```

### **9.1 What is the buddy allocator?**

Suppose the kernel wants 1 page, 2 pages, 4 pages, or 8 pages.

The buddy allocator manages free memory in blocks whose sizes are powers of two.

| Order | Number of pages | Size with 4 KB pages |
| ----- | --------------- | -------------------- |
| 0     | 1               | 4 KB                 |
| 1     | 2               | 8 KB                 |
| 2     | 4               | 16 KB                |
| 3     | 8               | 32 KB                |
| 4     | 16              | 64 KB                |
| 5     | 32              | 128 KB               |

For example, suppose the allocator has a free block of 8 pages:

```plaintext
Order 3: 8 pages
          |
          | Request 2 pages
          v
      Split block
          |
          +---- 4 pages
          |
          +---- 2 pages  <-- allocated
          |
          +---- 2 pages  <-- free
```

The allocator splits larger blocks into smaller blocks when necessary.

When adjacent buddy blocks are both free and can be merged, the allocator can combine them into a larger block.

This helps the kernel satisfy allocations of different sizes while managing fragmentation.

### **9.2 How does Linux transition from memblock to buddy?**

Conceptually, the sequence is:

```plaintext
Physical RAM discovered
          |
          v
      memblock
          |
          +---- Reserve kernel image
          |
          +---- Reserve DTB and other regions
          |
          +---- Allocate early boot memory
          |
          v
Initialize page metadata
          |
          v
Initialize memory zones
          |
          v
Prepare free-page lists
          |
          v
Release eligible RAM pages
          |
          v
    Buddy allocator
```

A key detail: not all RAM is released to the buddy allocator.

The kernel image, certain firmware regions, reserved-memory areas, and other in-use pages must remain reserved.

Some temporary reservations are released when the kernel no longer needs them.

### **9.3 What happens to memblock after that?**

Once the normal page allocator has been initialized, memblock is no longer the primary allocator for normal runtime memory requests.

The buddy allocator takes over normal physical page allocation.

The slab allocator is also initialized later and provides the familiar kernel object-allocation interfaces such as:

```c
kmalloc()
kzalloc()
```

So the broad relationship is:

```plaintext
Early boot:
    memblock

Normal physical page allocation:
    buddy allocator

Kernel object allocation:
    SLAB / SLUB allocator
```

Do not confuse these three. They solve related but different allocation problems.

## **10. What happens to&#x20;**`kmalloc()`**&#x20;during boot?**

You may wonder:

> If `kmalloc()` is used throughout Linux, how can the kernel call it before the buddy allocator is ready?

The answer is that the normal `kmalloc()`/slab infrastructure is not available at the very beginning of boot.

Early boot code uses mechanisms such as memblock for allocations that must happen before the normal allocators are ready.

Later, Linux initializes the page allocator and slab allocator. After the required initialization stages, normal kernel code can use `kmalloc()`.

A simplified timeline:

| Boot stage                          | Memory allocation mechanism                         |
| ----------------------------------- | --------------------------------------------------- |
| Very early kernel startup           | Static data, early architecture-specific mechanisms |
| Early memory initialization         | memblock                                            |
| Physical page allocator initialized | Buddy allocator                                     |
| Slab allocator initialized          | `kmalloc()`, `kzalloc()` and related APIs           |

This is useful when debugging early boot crashes: a function that calls `kmalloc()` cannot be assumed safe at every point during startup.

## **11. Full example: 4 GB ARM64 board**

Let's put everything together.

Assume an example ARM64 development board:

- 4 GB DDR.
- RAM starts at `0x80000000`.
- Linux kernel image loaded at `0x80080000`.
- A 16 MB reserved region exists at `0x9f000000`.
- Page size is 4 KB.

These are illustrative addresses, not a real board's guaranteed memory map.

### **Step 1 — Bootloader initializes DDR**

```plaintext
DDR controller configured
DDR PHY initialized
DRAM training completed
```

Now physical RAM can be accessed.

### **Step 2 — Bootloader loads Linux and DTB**

```plaintext
Kernel image -> RAM
DTB          -> RAM
```

The bootloader passes the DTB physical address in `x0` according to the ARM64 boot protocol.

### **Step 3 — Linux enters&#x20;**`head.S`

```plaintext
arch/arm64/kernel/head.S
```

The kernel performs early CPU setup and establishes the initial mappings required for startup.

### **Step 4 — Linux discovers RAM**

It parses the device tree and discovers:

```plaintext
RAM base = 0x80000000
RAM size = 0x100000000
```

### **Step 5 — Linux reserves important regions**

Conceptually:

```plaintext
Kernel image       -> reserved
DTB                -> reserved while needed
Secure memory      -> reserved
Other boot memory  -> reserved as required
```

### **Step 6 — memblock allocates early memory**

The kernel uses memblock to allocate memory for early data structures and reserve the resulting ranges.

### **Step 7 — Linux initializes page metadata**

The kernel prepares page descriptors for managed physical memory and establishes memory zones.

### **Step 8 — Linux initializes the buddy allocator**

Eligible pages are made available for normal page allocation.

### **Step 9 — Linux initializes the slab allocator**

Now normal kernel object allocations become available.

### **Step 10 — Normal Linux operation**

Drivers and kernel subsystems can use APIs such as:

```c
struct page *page;
void *buffer;

page = alloc_pages(GFP_KERNEL, 0);

buffer = kmalloc(1024, GFP_KERNEL);
```

The first request asks for a physical page allocation through the page allocator. The second asks for a kernel object allocation through the slab allocator.

## **12. Source code: where should you study?**

For a Linux BSP engineer, understanding the concepts is important, but learning to navigate the source code is equally important.

Here are the main files to explore.

| Source file                 | What to study                               |
| --------------------------- | ------------------------------------------- |
| `arch/arm64/kernel/head.S`  | ARM64 kernel entry and early setup          |
| `arch/arm64/kernel/setup.c` | ARM64 platform and early architecture setup |
| `arch/arm64/mm/mmu.c`       | ARM64 page tables and memory mappings       |
| `arch/arm64/mm/init.c`      | ARM64 memory initialization                 |
| `mm/memblock.c`             | Early physical memory allocator             |
| `mm/page_alloc.c`           | Buddy allocator and page allocation         |
| `mm/slab_common.c`          | Common slab allocator infrastructure        |
| `mm/slub.c`                 | SLUB allocator implementation               |
| `drivers/of/fdt.c`          | Flattened Device Tree processing            |
| `include/linux/memblock.h`  | memblock interfaces and declarations        |

### **12.1 Useful commands to explore the source**

From your Linux kernel source directory:

**Find the ARM64 setup function:**

```bash
grep -n "setup_arch" arch/arm64/kernel/setup.c
```

**Find memblock functions:**

```bash
grep -n "memblock_alloc" mm/memblock.c
grep -n "memblock_reserve" mm/memblock.c
```

**Find the ARM64 memory initialization function:**

```bash
grep -n "mem_init" arch/arm64/mm/init.c
```

**Find buddy allocator functions:**

```bash
grep -n "alloc_pages" mm/page_alloc.c
grep -n "free_pages" mm/page_alloc.c
```

**Find the early page-table setup:**

```bash
grep -n -E "create.*tables|map.*kernel|__create_page_tables" \
    arch/arm64/kernel/head.S
```

These commands help locate relevant code, but function names and call sequences can change between kernel versions. Follow the actual call chain in the source tree you're building.

## **13. How can you observe memory initialization on a running board?**

After Linux boots, you can inspect the memory map and allocator state.

### **Command 1 —&#x20;**`/proc/iomem`

```bash
cat /proc/iomem
```

This shows the kernel's view of physical address ranges and resources.

You may see entries for:

- System RAM.
- Kernel code and data.
- Reserved regions.
- Device MMIO regions.

The exact output depends on the board and kernel configuration.

### **Command 2 —&#x20;**`/proc/meminfo`

```bash
cat /proc/meminfo
```

Useful fields include:

```plaintext
MemTotal
MemFree
MemAvailable
Buffers
Cached
Slab
SReclaimable
SUnreclaim
```

This tells you about the memory state after boot, not the exact history of every early allocation.

### **Command 3 — Boot logs**

```bash
dmesg | grep -Ei "memory|memblock|reserved|zone|DMA"
```

Look for memory discovery, reserved regions, zone setup and allocator initialization messages.

### **Command 4 — Device Tree memory description**

If the DTB is available in your build tree, inspect the DTS source or decompile the DTB:

```bash
dtc -I dtb -O dts -o board.dts board.dtb
```

Then search:

```bash
grep -n -A10 -B2 "memory@" board.dts
grep -n -A20 "reserved-memory" board.dts
```

This is particularly useful when comparing what the board description says with what Linux reports.

## **14. Important concepts to remember**

Let's summarize the complete chapter:

| Concept            | Remember this                                                      |
| ------------------ | ------------------------------------------------------------------ |
| DDR initialization | Normally performed by boot firmware before Linux starts            |
| Device Tree        | Describes physical RAM and reserved hardware regions               |
| `head.S`           | ARM64 early kernel entry and setup                                 |
| Early page tables  | Provide mappings needed during kernel startup                      |
| memblock           | Manages physical memory ranges during early boot                   |
| `struct page`      | Metadata describing managed physical page frames                   |
| Memory zones       | Organize physical memory according to allocation constraints       |
| Buddy allocator    | Manages free physical pages during normal operation                |
| SLUB               | Provides kernel object allocation through APIs such as `kmalloc()` |

The most important distinction is:

**memblock prepares memory during early boot. The buddy allocator manages physical pages during normal operation. SLUB provides convenient object allocation on top of the page allocator.**

## **15. Test your understanding**

Try answering these questions without looking at the explanations above.

**Chapter 05 knowledge check**

0 / 6 answered

**1. Who normally initializes the DDR controller and DDR PHY before Linux starts?**

Linux buddy allocator

Boot firmware / bootloader

Linux slab allocator

Device Tree compiler

**2. How does ARM64 Linux normally receive the physical address of the DTB?**

Register x0

Register x1

TTBR0_EL1

SCTLR_EL1

**3. What is memblock mainly used for?**

Normal userspace malloc

Early boot physical memory management

USB device enumeration

CPU scheduling

**4. Which allocator manages free physical pages during normal operation?**

memblock

SLUB

Buddy allocator

Device Tree

**5. What does struct page represent?**

The contents of a file

Metadata for a managed physical page frame

A device tree node

A CPU register

**6. Which source file contains the main Linux buddy allocator implementation?**

mm/page_alloc.c

drivers/of/fdt.c

arch/arm64/kernel/head.S

mm/memblock.c

Check my answers

## **16. What comes next?**

Chapter 05 completed

# **Chapter 06 — Linux Physical Page Allocation and Buddy Allocator**

In the next chapter, we will go deeper into the normal physical page allocator.

Topics:

1. What is a PFN and how does Linux calculate it?
2. How `struct page` relates to physical memory.
3. How `alloc_pages()` works internally.
4. Buddy allocator orders and splitting.
5. How free pages merge back into larger blocks.
6. GFP flags such as `GFP_KERNEL` and `GFP_ATOMIC`.
7. What happens when memory is fragmented.
8. How a device driver requests and releases physical pages.

One practical suggestion: keep the Chapter 05 source files open while studying your kernel tree. Follow the boot sequence from `head.S` into the architecture setup, then inspect memblock and the page allocator. That will connect the concepts to the actual code you will work with as a BSP engineer.&#x20;
