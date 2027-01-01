### Chapter 01 — Computer Memory Architecture

Before we start studying Linux kernel memory management, we need to understand how memory works at the hardware level.

Imagine you are writing a Linux device driver. You call:

```c
buffer = kmalloc(4096, GFP_KERNEL);
```

Where does this memory actually come from?

* Is it coming directly from RAM?

* Does the CPU communicate with RAM directly?

* Does the MMU participate?

* Does the CPU cache participate?

* Who decides which physical memory location is allocated?

* How does the hardware know where the requested memory is located?

To answer these questions, we first need to understand the computer's memory architecture.

Our goal in this chapter is to build a mental picture of the complete hardware architecture, so that when we enter Linux kernel source code later, every component has a clear purpose.

### 1.1 What is memory in a computer system?

At the most fundamental level, memory is hardware that stores information.

A computer needs to store several kinds of information:

* Instructions that the CPU needs to execute.

* Data on which the CPU performs operations.

* Operating system code and data.

* Application code and data.

* Temporary information generated while programs execute.

For example, consider this C program:

```c
int main(void)
{
    int a = 10;
    int b = 20;

    int result = a + b;

    return result;
}
```

When this program executes, several things happen:

* The program instructions are stored in memory.

* The variables `a`, `b` and `result` need storage.

* The CPU fetches instructions.

* The CPU reads the operands.

* The CPU performs addition.

* The result is stored somewhere.

The important point is that the CPU needs different types of storage for different purposes.

This is why computers don't use just one type of memory.

### 1.2 Complete computer memory architecture

Let's first look at the big picture.

![Computer Fundamentals (2): Memory and Cache Systems · Chen Kai Blog](https://images.openai.com/static-rsc-4/FuYjHQ6JxSrx1oETJK_yZx6VNyyAwEbt7AjjV8RbaXQ3wwpIAbffWNPFYQa8oGvWBoACTdUswIiFa4NLI7IsMNFA_c7GpfeGLrdx6jf7Z5WlJyg691g_Q7sAojPbgztlUY4xZxrG15cOzVRzV0avvI7gPmUeuNHXY371JxJBAz31ODLdZVzMYqotbubRIzNR?purpose=fullsize)

A simplified memory hierarchy looks like this:

### Memory hierarchy

CPU Registers

Inside CPU · Fastest · Very small

L1 Cache

Very fast · Usually per CPU core

L2 Cache

Larger · Usually per core

L3 Cache

Often shared across cores

Main Memory — DDR RAM

Large capacity · Volatile

Secondary Storage — SSD / eMMC / UFS

Persistent storage · Much larger capacity

Conceptual hierarchy, not a literal physical wiring diagram.

Notice three important trends:

* Moving upward generally means faster access.

* Moving upward generally means smaller storage capacity.

* Moving downward generally means larger capacity but slower access.

Why do we need this hierarchy?

Because building an entire computer with only the fastest memory would be extremely expensive and impractical.

Instead, computer architects combine different types of memory to balance performance, capacity and cost.

Let's understand each component.

### 1.3 CPU registers

![PPT - The Processor: Datapath &amp; Control PowerPoint Presentation, free download - ID:4855933](https://images.openai.com/static-rsc-4/sHmxNkGDKiOlqz6LrY7-viMYkSTD3We22BC-GYppcU8xemduuLnOBg46zNPDL-UuVtOnS3wmKXoWkJYA0bGamdD4wUTYzOTIjW_yyl-z6iuLTl3MKHSqzoFUI6tqb3R_fd8AhcmMSrYLBg-d4DLtOlcPKPwRnL9z5358BXDxSGjCSgdLMcDqwszwtzJuYBYK?purpose=fullsize)

Registers are very small storage locations inside the CPU.

They hold values that the CPU is actively using.

For example:

```c
int a = 10;
int b = 20;
int result = a + b;
```

The compiler may generate instructions conceptually similar to:

```asm
MOV X0, #10
MOV X1, #20
ADD X2, X0, X1
```

Here:

* `X0` stores 10.

* `X1` stores 20.

* `X2` stores 30.

These are ARM64 general-purpose registers.

The CPU's arithmetic logic unit (ALU) operates on register values.

Important: Registers are not RAM. They are part of the processor's internal architecture.

Some important ARM64 register categories include:

| Register type    | Purpose                                  |
| ---------------- | ---------------------------------------- |
| X0–X30           | General-purpose registers                |
| SP               | Stack pointer                            |
| PC               | Program counter                          |
| PSTATE           | Processor state                          |
| System registers | Control and configure processor features |

We will encounter registers again when studying page-table configuration and the ARM MMU.

### 1.4 Cache memory — SRAM

Now imagine that the CPU needs to access RAM for every instruction and every piece of data.

This would be very slow compared with the speed at which modern CPUs execute instructions.

To reduce this delay, processors use cache memory.

Most CPU caches are implemented using SRAM (Static Random Access Memory).

![💵 캐시가 동작하는 아주 구체적인 원리](https://images.openai.com/static-rsc-4/pHVupbu-LCojO4vasoPfM18kNdOtLgVtS1jLDlVLIazwrouT8R3tJPqPojoxnapj4NnmHc4pqgXXCklWliZiw2iVixp_s-zpCSQNpME5h9OnBaxVN-nzDJn9EIABJ7KRLaJPbtYGzSyZduD14Pr4EM0QqyZIuRa1SdudxNK07xfPkfWiHyDw3SvU3DLLAKq9?purpose=fullsize)

SRAM is faster than typical DRAM, but it is more expensive per bit and takes more chip area.

Let's understand the cache levels.

L1 cache

* Very close to the CPU execution units.

* Usually private to a CPU core.

* Typically divided into instruction cache and data cache.

L2 cache

* Usually larger than L1.

* Usually private to a core, although implementations vary.

L3 cache

* Often shared between multiple CPU cores.

* Larger than L2.

* Generally has higher access latency than L1 and L2.

For example, suppose an ARM processor has four CPU cores.

A possible design is:

![The Two-Faced CPU: The Hybrid Harvard & Von Neumann Soul of Your Processor | by Dinesh | Medium](https://images.openai.com/static-rsc-4/O_lzqt0z46lQgqjU0_Sn485uZ7BoU-euNSCA2E6ZWxFQCSe4HmUM1YAkycecK0tRG5t1JQodpBWX6kMplVoc3gZbnlVCOZmcFEZhRQaYK70dsGTz4eqqeEGxzoHEL483G4qvJVdgm2YP-qA0CR5QMYxgvvNz1JMnGv8-e6k8jwKKhwoQ-cx30c0EJF4HwrKR?purpose=fullsize)

The exact cache organization depends on the processor. Not every ARM processor has an L3 cache.

### What happens when the CPU needs data?

Suppose the CPU needs the value stored at some memory address.

The simplified process is:

* CPU checks L1 cache.

* If the data is not there, it checks L2.

* If not found, it checks L3, if present.

* If not found, it accesses main memory.

* The fetched data can be brought into the cache hierarchy.

This is called a cache hit or cache miss.

* Cache hit: requested data is found in the cache.

* Cache miss: requested data is not found at that cache level.

We will explore cache lines, cache policies, write-back, write-through and cache coherency in a later chapter.

### 1.5 Main memory — DRAM

Now we reach one of the most important components for Linux kernel memory management: DRAM (Dynamic Random Access Memory).

![DDR4 ou DDR5: quando a troca compensa e quando é só gasto - Canaltech](https://images.openai.com/static-rsc-4/hcRFMDrHyeE_jtrP3fBpZot1BasWfYzZN7CHT5sIa0HvRxDig0C95UUCuvQNWsRuuvMK-hcER6nC0Cxd9lrlKiGJDOfx8CEtkoVCr9P0q78XUBsuKppdQpS_BSCgOPJ8EgS4skjfj-HmJ0Lu4GsbJNTe6Ylat7Cax2ppqwWZ0-NWOvZ0HBBCjMFiiwkGVt2s?purpose=fullsize)

This is what we generally call system RAM.

When you execute an application, its code and data are generally loaded from persistent storage into RAM before the CPU uses them.

The Linux kernel also resides in RAM while running.

### Why is it called dynamic RAM?

DRAM stores information using tiny capacitors and transistors.

A simplified DRAM cell contains:

* A capacitor that stores electrical charge.

* A transistor that controls access to the stored charge.

![PPT - DRAM background Fully-Buffered DIMM Memory Architectures: Understanding Mechanisms, Overheads and Scaling, Garnesh, HPCA PowerPoint Presentation - ID:1279850](https://images.openai.com/static-rsc-4/wL2d6uCOCT-ddXv8YErZ_nsIH8tlMWJfdXvrDF8oyPCbemSGGwcUI_nElouFy2l30tmKEKW32RydfHEPJAgsIR5bTQJFUeNBRPnl_QucFafZMCbHaDbInETAT5KdjVrzeHMFQAjXSadfzwDWEWM99EfTGsEIC2gL5KA3yTbw9JOAxNuhRFFkD2lQUlEfId_3?purpose=fullsize)

The capacitor represents a stored bit.

However, the electrical charge gradually leaks away. Therefore, DRAM needs periodic refreshing to retain its contents.

This is why it is called Dynamic RAM.

### SRAM vs DRAM

This is an important comparison.

| Feature           | SRAM               | DRAM                     |
| ----------------- | ------------------ | ------------------------ |
| Full name         | Static RAM         | Dynamic RAM              |
| Storage mechanism | Flip-flop circuits | Capacitor and transistor |
| Refresh required  | No                 | Yes                      |
| Speed             | Generally faster   | Generally slower         |
| Cost per bit      | Higher             | Lower                    |
| Typical usage     | CPU caches         | Main system RAM          |

Remember:

* CPU caches generally use SRAM.

* Main system memory generally uses DRAM.

There are implementation variations, but this is the fundamental distinction.

### 1.6 What exactly is DDR RAM?

You may have seen these terms:

* DDR3

* DDR4

* DDR5

* LPDDR4

* LPDDR5

DDR stands for Double Data Rate.

It is a memory technology that transfers data on both edges of a clock cycle.

![Kingston Fury Beast DDR5-6000 C40 2x32GB Review: Competent Performance | Tom's Hardware](https://images.openai.com/static-rsc-4/cmwLt6Tw_BrKlqdT26LE_Gmbs2WwkRY1FlBjsyB79hJZV9WeDB9Ri13s8HtXha6BTlf13IsqYq-K2TmpboTDgxgtazaqom9eZR-YKN76UBTbTRADq9Y4gDjL6he74X1kQv5yMO_ryQCriSqUW3NcBGRh9OAqrmjxCcPfB5p6_Reg8rb1H0Dj5_2Go0NPkjrl?purpose=fullsize)

For mobile and embedded ARM platforms, LPDDR is particularly important.

For example:

* Android smartphones commonly use LPDDR.

* Embedded ARM boards may use DDR4 or LPDDR4.

* Automotive and industrial SoCs may use different DDR generations depending on design requirements.

### How does DDR communicate with the processor?

The CPU does not normally connect directly to the DRAM chips.

There is an important hardware component between them:

Memory Controller.

This is our next major component.

### 1.7 Memory Controller — the bridge to RAM

![Micron and Synopsys Accelerate Automotive and AI Innovation with DLEP | Micron Technology Inc.](https://images.openai.com/static-rsc-4/omU12LshTgEua-1YZYQw6aVuzE8otQhabYL_MtjD1rvKmYpPrWKs3SD_ssylDhIkqmHHrL6aGWGfwo1uOGvbQVWfWYAslS71xXzRwLQ-1bixa8N1wKmYl_d4cSrKT46jqci0KaDPle6vYSLdyggb6djHyjcEqJhqM3rB0U_Fg25krtme1WTBRf0bExdZqr_0?purpose=fullsize)

The memory controller manages communication with external DRAM.

Its responsibilities include:

* Receiving memory access requests.

* Scheduling memory transactions.

* Translating system memory addresses into DRAM organization and locations.

* Managing DRAM timing requirements.

* Managing refresh operations.

* Managing read and write transactions.

Let's understand its place in the system.

### Simplified hardware connection

CPU Core

Execution units and registers

Cache hierarchy

System interconnect

AMBA AXI / ACE / CHI, depending on SoC

Memory Controller

DDR transaction scheduling and control

DDR PHY

Electrical signalling and timing interface

DDR DRAM

Physical memory storage

A small but important distinction:

* Memory controller decides and schedules what memory transactions need to happen.

* DDR PHY provides the physical interface for communication with DRAM.

* DRAM stores the actual bits.

On modern SoCs, the controller and PHY may be separate hardware IP blocks, even when integrated into the same chip.

### What is the system interconnect?

The CPU, GPU, memory controller, DMA engines and other hardware blocks need to communicate.

They use an on-chip interconnect.

In ARM-based systems, you will encounter AMBA technologies such as:

* AXI — Advanced eXtensible Interface.

* ACE — AXI Coherency Extensions.

* CHI — Coherent Hub Interface.

These define communication protocols and transaction behaviour between hardware components.

This is particularly important for BSP engineers because device drivers, DMA, IOMMU and cache coherency all interact with this hardware architecture.

### 1.8 Where does the MMU fit?

Now we reach a very important component.

MMU stands for Memory Management Unit.

![CPU入门扫盲篇之MMU内存管理单元------万字长文带你搞定MMU&TLB&TWU-CSDN博客](https://images.openai.com/static-rsc-4/ViVMbbI_z1swhs8Est7duxqHvsWt197UX2Fd6dF-gKBGXYseZMS7BrKRqWLECNCyrtUhmOZkHF24gq03BdCr2e6CjeNzeEYuVGl2hPmEcKaKvKSDqWt-qNMzyZtU41dnZJC4iXAoo2Pp1IHyWnwiAVP3Y_YZWLy4HlcmtcVqCCZlkazFaLn0hjYG2uBMmNom?purpose=fullsize)

The MMU is hardware inside the processor system that translates virtual addresses into physical addresses and enforces memory access permissions.

Let's take an example.

Suppose an application accesses:

```c
int value = 100;

printf("%d\n", value);
```

The address used by the application is generally a virtual address.

But RAM is accessed using physical addresses.

The MMU performs the translation.

CPU generates virtual address

### 0x40001000

MMU

Uses TLB and page-table information

Physical address

### 0x80001000

Physical memory

Memory controller and DRAM

Illustrative addresses only. Actual translation depends on the page tables.

The MMU also handles access permissions, memory attributes and translation faults.

But one thing is important:

The MMU does not allocate physical memory.

The Linux kernel manages memory allocation and maintains the page tables that the MMU uses.

We will study this relationship in detail in Chapter 03 and Chapter 04.

### 1.9 Putting all hardware components together

Let's now connect everything.

![Arm Community](https://images.openai.com/static-rsc-4/phTFg5m3jvzm7sZSDFwPeJpdmSZ0-m-tyQdJ6CZgYiJ-qtrH5DZ6DYcjQgUKQYyI6clhyqPCWRFlxP1SvEv6mDQpW3mcyCNCnzqpXejeF-2mUziqtQ7z7iJF2-x1KyzYPJ1tdJi-n3rpg-SuH-dx8e2UtLc1f8Ohd1BFMJxVG-_TUOvq2SaBcGrcgKa9a0CI?purpose=fullsize)

Consider an ARM-based Android device.

Its memory architecture may contain:

| Component         | Hardware responsibility                         |
| ----------------- | ----------------------------------------------- |
| CPU core          | Executes instructions                           |
| Registers         | Hold immediate working values                   |
| L1/L2/L3          | Store recently used instructions and data       |
| MMU               | Virtual-to-physical translation and permissions |
| TLB               | Caches address translations                     |
| Interconnect      | Connects hardware components                    |
| Memory controller | Manages DRAM transactions                       |
| DDR PHY           | Handles physical DRAM interface                 |
| DDR RAM           | Stores system data                              |
| IOMMU             | Translates and controls device DMA addresses    |

Notice the IOMMU.

It is particularly important when devices such as GPUs, USB controllers and other DMA-capable peripherals access memory.

We will cover it in our DMA chapter.

### 1.10 How does Linux interact with this hardware?

So far, we have discussed hardware.

But Linux is responsible for managing the memory resources and configuring the hardware to use them correctly.

Here is the relationship:

Applications

malloc(), mmap(), program execution

Linux kernel memory management

Virtual memory, physical page allocation, page tables, reclaim

CPU memory-management hardware

MMU, TLB, caches and memory attributes

Memory controller and DDR RAM

Physical memory transactions and storage

For example, when Linux allocates memory using `kmalloc()`:

* A kernel subsystem or driver requests memory.

* The Linux kernel memory allocator finds suitable available memory.

* The allocator returns a kernel virtual address.

* The CPU accesses that address using the configured translation and memory attributes.

* The MMU translates the address when required.

* The cache hierarchy and memory system handle the actual access.

We will trace this entire operation when studying kernel memory allocation.

### 1.11 Important distinction: Physical memory vs virtual memory

Before finishing this chapter, make sure you understand these three terms.

| Term             | Meaning                                                              |
| ---------------- | -------------------------------------------------------------------- |
| Virtual address  | Address used by software and interpreted through address translation |
| Physical address | Address in the system's physical address space                       |
| RAM location     | Actual storage location in the DRAM device                           |

These are related, but they are not interchangeable.

Also, remember that physical address space can contain memory-mapped peripherals and other hardware regions, not just RAM.

For Linux BSP development, this distinction becomes extremely important when working with:

* Device tree `reg` properties.

* `ioremap()`.

* `readl()` and `writel()`.

* DMA buffers.

* Reserved memory.

We will connect these concepts later.

### 1.12 Chapter 01 — What you should remember

Let's consolidate the complete picture.

| Component            | Main responsibility                                 |
| -------------------- | --------------------------------------------------- |
| Registers            | Store CPU working values                            |
| SRAM                 | Fast storage, commonly used in CPU caches           |
| L1/L2/L3             | Reduce CPU access latency                           |
| DRAM                 | Main system memory                                  |
| DDR controller       | Manage DRAM operations                              |
| DDR PHY              | Physical interface to DRAM                          |
| Interconnect         | Transfer transactions between SoC components        |
| MMU                  | Translate virtual addresses and enforce permissions |
| TLB                  | Cache virtual-to-physical translations              |
| Linux memory manager | Manage allocation, mappings and memory usage        |

### 1.13 Check your understanding

I want you to answer these questions before we move to Chapter 02.

Knowledge check

5 / 5 answered

1\. Why does a CPU need cache when it already has RAM?

RAM cannot store instructions

Cache reduces the latency of accessing frequently used data

Cache replaces the MMU

Correct

Cache keeps recently or frequently used data close to the CPU.

2\. Which memory technology is generally used for CPU caches?

DRAM

NAND Flash

SRAM

Correct

SRAM is generally used for CPU caches because of its speed.

3\. Which hardware component manages communication with DDR RAM?

Memory controller

ALU

TLB

Correct

The memory controller schedules and manages DRAM transactions.

4\. Does the MMU allocate physical memory?

Yes

No

Correct

Linux manages allocation. The MMU performs address translation and permission checks.

5\. What is the purpose of the TLB?

Store application files

Cache address translations

Refresh DRAM

Correct

The TLB caches recently used virtual-to-physical address translations.

### Score: 5 / 5

Try again

### Next: Chapter 02 — How CPU accesses memory

This is where we will go deeper into actual hardware transactions.

We will study:

* What happens electrically when the CPU reads data?

* What are address bus, data bus and control signals?

* How does a CPU load/store instruction initiate a memory access?

* How do AXI transactions work?

* How does a memory request travel through the SoC interconnect?

* How does the memory controller select a DRAM location?

* What happens during a read and write transaction?

* How do cache hits and cache misses affect the transaction?

Our ultimate goal: Trace one memory read from an ARM CPU instruction all the way to the physical DRAM and back.

Chapter 01 completed

We have established the hardware vocabulary. In Chapter 02, we will start following actual memory transactions rather than just learning component definitions.
