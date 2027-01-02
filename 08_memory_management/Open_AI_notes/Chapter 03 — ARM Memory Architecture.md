# **Chapter 03 — ARM Memory Architecture**



Chapter 03 · Started

ARMv8-A / AArch64



In the previous two chapters, we established two things:

- **Chapter 01:** What hardware components make up a computer's memory architecture.
- **Chapter 02:** How the CPU accesses memory through caches, the MMU, the SoC interconnect and DDR.

Now we are going to study the ARM architecture in detail.

This chapter is particularly important for Linux BSP engineers because Linux running on ARM depends heavily on the ARM MMU, translation tables, TLB, memory attributes and exception levels.

Our main objective is to understand:

**How does an ARM processor translate a virtual address into a physical address, and how does Linux configure and manage that translation?**

We will use ARMv8-A with AArch64 as our reference architecture.

# **3.1 First understand ARM architecture**

ARM is a processor architecture designed by Arm.

You will encounter ARM processors in:

- Android smartphones.
- Embedded Linux boards.
- Automotive systems.
- Networking equipment.
- Industrial devices.
- Servers.

Examples of ARM processor families include Cortex-A, Cortex-R and Cortex-M.

For our Linux kernel memory-management journey, we will primarily focus on Cortex-A processors.

Why?

Because Cortex-A processors are commonly used to run Linux with virtual memory and an MMU.

[How Arm gained chip dominance with Apple, Nvidia, Amazon and Qualcomm](https://images.openai.com/static-rsc-4/1XEGqHYC9IWolhK_XNdI4AUp2V0JfcL6qCJvs5SkOXJIsqL8KdVVQoCZosEHeu0CpJPJR7QbBaLYISLpH_t_ZYV6Kh655SyI6pG0YGVx21cbp-xJv2Kb5EaVBdr2vr_dkKCEw1oCLndX7aDebOk0M8wgaWGF1ePNp9WgEyjVRpY?purpose=inline)

[cnbc.com](https://www.cnbc.com/2023/11/09/how-arm-gained-chip-dominance-with-apple-nvidia-amazon-and-qualcomm.html?utm_source=chatgpt.com)

## **3.1.1 ARM architecture versus ARM processor**

These two terms are not the same.

| Term             | Meaning                                                                  |
| ---------------- | ------------------------------------------------------------------------ |
| ARM architecture | Defines instruction set, registers, memory model and processor behaviour |
| Cortex-A         | A family of processor implementations based on ARM architecture          |
| ARMv8-A          | An ARM application processor architecture version                        |
| AArch64          | The 64-bit execution state of ARM architecture                           |
| SoC              | Complete chip integrating CPU, memory controller, GPU and peripherals    |

For example:

A smartphone SoC may contain a Cortex-A CPU implementing ARMv8-A, running Linux in AArch64 execution state.

The ARM architecture defines how the CPU behaves. The SoC manufacturer integrates the processor with the rest of the hardware.

# **3.2 What is AArch64?**

ARMv8-A supports two main execution states:

1. AArch64 — 64-bit execution state.
2. AArch32 — 32-bit execution state.

## **ARM execution states**

**AArch64**

64-bit

- 64-bit general-purpose registers.
- 64-bit instruction set.
- 64-bit execution state.
- Used by modern 64-bit Android and Linux systems.

**AArch32**

32-bit

- 32-bit execution state.
- ARM and Thumb instruction sets.
- Used by 32-bit software environments.

For our discussions, assume Linux is running in AArch64.

One important point:

Although AArch64 provides a 64-bit architecture, the processor does not necessarily implement a full 64-bit virtual address space.

The implemented virtual address width is configurable and architecture-dependent.

This becomes important when we study page tables.

# **3.3 ARM Exception Levels — EL0, EL1, EL2 and EL3**

Before studying the MMU, we need to understand ARM exception levels.

Why?

Because the MMU configuration and memory translation regime depend on the processor's execution level.

ARMv8-A defines four exception levels.

[ARM64 Exception Levels and Security States - ElseWhere](https://images.openai.com/static-rsc-4/7RC1kD66raPtpozvAfMQqkItNaDPrEXAOR-VZs06JlCrJYcx5syXO-TrZmwzmpECAEBFssrmxqOmtRrqGozb9Znk0qrXPFjfPW5WkU-8bhrnCPwM8ZzX32fiasBjXOgFh4cW9Cw0SLIzB3RONxm-tybz0wDLuilIvg_2kdX9ZbU?purpose=inline)

[duetorun.com](https://duetorun.com/blog/20230603/a64-exception-level/?utm_source=chatgpt.com)

Let's understand each one.

## **EL0 — User application level**

This is where normal user-space applications execute.

Examples:

- Android applications.
- Linux command-line programs.
- Shell.
- User-space libraries.

Suppose you execute:

```c
int main(void)
{
    int a = 10;
    return a;
}
```

This program generally executes at EL0.

EL0 has restricted privileges.

It cannot directly perform privileged operations such as modifying the kernel's MMU configuration registers.

## **EL1 — Kernel level**

This is where the operating system kernel normally executes.

In a typical Linux ARM64 system:

- User applications execute at EL0.
- Linux kernel executes at EL1.

The kernel performs privileged operations such as:

- Managing page tables.
- Configuring translation registers.
- Handling exceptions.
- Managing memory.
- Controlling hardware.

For example, Linux manages translation configuration through system registers such as:

```plaintext
TTBR0_EL1
TTBR1_EL1
TCR_EL1
MAIR_EL1
SCTLR_EL1
```

We will study these shortly.

## **EL2 — Hypervisor level**

EL2 is used for virtualization.

For example, when running virtual machines, a hypervisor can execute at EL2.

It manages virtual machines and provides another level of memory translation.

In ARM virtualization, the stage-2 translation mechanism is particularly important.

## **EL3 — Secure monitor level**

EL3 is used for secure monitor functionality.

It is associated with transitions between Secure and Non-secure states in systems implementing the relevant security architecture.

For example, Trusted Firmware-A commonly executes at EL3 in many ARM systems.

### **Exception-level summary**

| Exception level | Typical role      |
| --------------- | ----------------- |
| EL0             | User applications |
| EL1             | Linux kernel      |
| EL2             | Hypervisor        |
| EL3             | Secure monitor    |

**Typical Linux execution**

**EL0 — User space**

Application, libc, shell

System calls / exceptions

**EL1 — Linux kernel**

Memory management, scheduler, drivers

**EL2 / EL3**

Optional virtualization and secure monitor environments

EL2 and EL3 are not simply successive layers that every ordinary memory access passes through.

**Important for BSP engineers:** A typical ARM64 Linux kernel runs at EL1, but its bootloader or firmware may execute at EL3 or EL2 before handing control to Linux.

# **3.4 What is the ARM MMU?**

Now we reach the central topic.

MMU stands for Memory Management Unit.

It is hardware that translates virtual addresses into physical addresses and enforces memory access permissions and attributes.

Why do we need it?

Imagine that two applications are running:

```plaintext
Application A
Virtual address: 0x40000000

Application B
Virtual address: 0x40000000
```

Both applications use the same virtual address.

Does that mean both applications access the same physical RAM?

No.

The operating system can map those virtual addresses to different physical pages.

For example:

```plaintext
Application A:
Virtual 0x40000000
        |
        v
Physical 0x80000000

Application B:
Virtual 0x40000000
        |
        v
Physical 0x90000000
```

The MMU performs the translation using page-table information configured by Linux.

This provides:

- Process isolation.
- Memory protection.
- Virtual memory.
- Flexible memory mapping.
- Controlled sharing of memory.

[RTOS und Hypervisor für Prozessoren mit MMU und MPU - Software - Elektroniknet](https://images.openai.com/static-rsc-4/xelmJjUX2Z6oB1rUDCKtEc7fP-FORZLRPVrO0PiM4UoqjTSCYBAEbbJ9TCYZnhl726E1ZSLt6siBPwDa_KncLq_IwwwG_e2o3H5xkHBDvTDhw1MyqF1JqwygoB3L25KupbPlPc6OVad4C7R2jsOXtYNVF6IxWujCgXmo9dhnOcg?purpose=inline)

[elektroniknet.de](https://www.elektroniknet.de/embedded/software/rtos-und-hypervisor-fuer-prozessoren-mit-mmu-und-mpu.199546.html?utm_source=chatgpt.com)

**Remember:** The Linux kernel manages the page tables. The ARM MMU uses those tables to perform hardware address translation.

# **3.5 Virtual address versus physical address in ARM**

Let's understand the translation process more deeply.

Suppose an application executes:

```c
int value = 100;
printf("%d\n", value);
```

The variable `value` resides at some virtual address.

For illustration:

```plaintext
Virtual address = 0x0000000040001000
```

The ARM MMU needs to translate this into a physical address.

For example:

```plaintext
Physical address = 0x0000000080001000
```

The CPU's memory system uses the translated physical address to access the physical address space.

**ARM address translation**

**Virtual address**

## **0x40001000**

**ARM MMU**

Translation table lookup

**Physical address**

## **0x80001000**

Illustrative mapping. Actual addresses depend on Linux page tables.

But how does the MMU know that `0x40001000` should map to `0x80001000`?

It needs a data structure containing the mapping.

That data structure is called a **page table**.

We will study page tables in detail in section 3.9.

First, let's understand the TLB.

# **3.6 What is TLB — Translation Lookaside Buffer?**

Suppose the CPU continuously accesses memory.

For every memory access, should the MMU walk through multiple levels of page tables?

That would be expensive.

To avoid repeatedly performing page-table walks, ARM processors use a hardware structure called the TLB.

TLB stands for Translation Lookaside Buffer.

**The TLB caches recently used address translations.**

[PPT - CENG334 Introduction to Operating Systems PowerPoint Presentation - ID:3959280](https://images.openai.com/static-rsc-4/16hHXsQ7VWgHCldhFI9fFicPQUE1XEzGq628_xuR5ae-sM3mqNiwu4TUXPg1kkrCNTKqZrc0SXAwpOLdX20X4nHR0mxXSow745JnITh8DB74IT7oqat25MntCgkqnprGAzdmMV2ywk1kIeY-POuQNlbQVKDN5zL3k8287n6nX6k?purpose=inline)

[slideserve.com](https://www.slideserve.com/tauret/ceng334-introduction-to-operating-systems?utm_source=chatgpt.com)

Let's take an example.

Suppose Linux has configured:

```plaintext
Virtual address: 0x40001000
Physical address: 0x80001000
```

The CPU accesses the virtual address.

### **Case A: TLB hit**

1. CPU generates virtual address.
2. MMU looks up the relevant TLB.
3. Matching translation is found.
4. Physical address and associated attributes are available.
5. Memory access proceeds without a new page-table walk.

This is called a TLB hit.

### **Case B: TLB miss**

1. CPU generates virtual address.
2. TLB lookup does not find a suitable translation.
3. Hardware performs a translation table walk, assuming the translation is enabled and the walk is valid.
4. The MMU reads the required page-table entries.
5. It obtains the physical address and attributes.
6. Translation information can be cached in the TLB.
7. The memory access proceeds.

This is called a TLB miss.

## **TLB hit versus TLB miss**

**TLB hit**

Fast path

Cached translation is available.

**TLB miss**

Translation walk

Hardware needs to consult page tables.

### **Important distinction: TLB miss versus page fault**

These two are NOT the same.

This is one of the most important concepts in memory management.

| TLB miss                                              | Page fault                                             |
| ----------------------------------------------------- | ------------------------------------------------------ |
| Translation is not cached in the TLB                  | Memory access cannot proceed normally                  |
| Hardware may walk page tables                         | Hardware reports a translation or permission exception |
| Often handled transparently by hardware               | Usually requires kernel exception handling             |
| Does not necessarily involve Linux page-fault handler | May involve Linux page-fault handler                   |

For example:

- TLB miss: Page-table entry exists and is valid; hardware discovers it through a page-table walk.
- Translation fault: Required page-table entry is invalid or translation is otherwise unavailable.

Linux may then allocate a page, establish a mapping or reject the access, depending on the situation.

We will explore this in our virtual memory chapter.

# **3.7 ARM translation tables — What are page tables?**

Now we can understand how the MMU knows which physical address corresponds to a virtual address.

Linux maintains page tables.

These are data structures stored in physical memory that describe virtual-to-physical mappings.

[Inside Arm64 MMU: Unicorn Emulator vs Apache NuttX RTOS](https://images.openai.com/static-rsc-4/CiebS7hpcqIzALe7bsbEnLFlSZ-T9seuyc8-4zqI7QkO3g2qpoYS-B5TzXrjMPNGw6HJahO0RWN5rabQeOpuEtVSmJ26RUHS3qR9KrTVUVHtfB1ZevIqw0ZyIFLNVy9UhBEhet3Ikim6CIgpr3radPdKtZoXN-_Z_B2edfrkQ-Y?purpose=inline)

[lupyuen.org](https://lupyuen.org/articles/unicorn3?utm_source=chatgpt.com)

In ARMv8-A AArch64, translation tables can have multiple levels.

For a common 4 KB translation granule with a 48-bit virtual address configuration, we can have four levels:

- Level 0
- Level 1
- Level 2
- Level 3

Let's understand the basic idea.

## **3.7.1 Why multiple levels?**

Imagine a system with a very large virtual address space.

If we created one enormous flat page table containing an entry for every possible page, we would waste a lot of memory.

Instead, ARM uses hierarchical translation tables.

Each table contains entries pointing to the next-level table or describing a mapped memory region.

This means Linux can allocate lower-level page tables only when needed.

## **3.7.2 Four-level page table example**

Suppose we use:

- 4 KB page granule.
- 48-bit virtual address.
- Four translation levels.

The virtual address is divided into fields:

**48-bit virtual address format**

## **9**

L0

## **9**

L1

## **9**

L2

## **9**

L3

## **12**

Offset

9 + 9 + 9 + 9 + 12 = 48 bits.

Each 9-bit field selects one of 512 entries in a page table.

The final 12-bit offset selects a byte inside a 4 KB page.

Why 12 bits?

Because:

\\[ 2^{12}=4096\text{ bytes}=4\text{ KB} \\]

Let's understand the translation step by step.

### **Step 1: CPU generates virtual address**

```plaintext
VA = 0x0000000040001000
```

### **Step 2: MMU extracts L0 index**

The first index identifies an entry in the Level 0 table.

### **Step 3: MMU extracts L1 index**

The selected L0 entry points to the next-level table.

The L1 index identifies an entry in that table.

### **Step 4: MMU extracts L2 index**

The next table entry is selected.

### **Step 5: MMU extracts L3 index**

The final table entry identifies the mapped physical page.

### **Step 6: Offset is combined**

The physical page address is combined with the 12-bit page offset.

The resulting address is the physical address.

[Linux物理内存管理 | 记录成长的痕迹](https://images.openai.com/static-rsc-4/m7VSfoNGDqoZSZSF6L3C8vBfnhFC9kRTQhXnqqF4N6J2fFaXcKAO-JaAI6a8tCW90L39W6GI3LIiA31y-qSvq1hKAtRhI6xvzRv-rAkwPp99fHZtZqYarKdcO-9BNWvRjZN1UUbO2Wxmi2Sa0gFOf4BIRVgc8fnLKDfwnNlrFRA?purpose=inline)

[joyxu.github.io](https://joyxu.github.io/2023/01/13/linux-physical-memory-management-md/?utm_source=chatgpt.com)

**Important:** Not every mapping requires all four levels. ARM supports block descriptors at intermediate levels, and the number of levels depends on the configured address size and granule.

For example, a 2 MB mapping can be represented by an L2 block descriptor in a typical 4 KB-granule configuration.

This makes translation efficient for large memory regions.

# **3.8 ARM memory page sizes and granules**

You will frequently encounter these page sizes:

| Granule | Page size   |
| ------- | ----------- |
| 4 KB    | 4096 bytes  |
| 16 KB   | 16384 bytes |
| 64 KB   | 65536 bytes |

These are ARM translation granules.

A translation granule determines the page-table layout and minimum page size for that translation regime.

For a 4 KB granule:

- Page offset is 12 bits.
- A typical table has 512 entries.
- Each descriptor occupies 8 bytes.
- One table occupies 4096 bytes.

For a 16 KB granule, the table organization is different.

Linux ARM64 can support different page-size configurations depending on the kernel configuration and platform.

For example, you may encounter:

```plaintext
CONFIG_ARM64_4K_PAGES
CONFIG_ARM64_16K_PAGES
CONFIG_ARM64_64K_PAGES
```

You can inspect the page size of a running Linux system using:

```bash
getconf PAGE_SIZE
```

Or:

```bash
cat /proc/self/smaps
```

The first command directly reports the system's base page size.

**BSP engineering takeaway:** Page size is not merely a Linux setting. It influences page-table layout, memory mappings, TLB behaviour and compatibility with platform components.

# **3.9 Important ARM MMU registers**

Now let's study some actual ARM system registers.

This is where ARM architecture starts connecting directly with Linux kernel source code.

There are several registers that control the MMU and address translation.

The most important ones for our learning are:

| Register    | Purpose                                                      |
| ----------- | ------------------------------------------------------------ |
| `TTBR0_EL1` | Holds the base address of the lower/EL0 translation table    |
| `TTBR1_EL1` | Holds the base address of the upper/kernel translation table |
| `TCR_EL1`   | Configures the translation regime                            |
| `MAIR_EL1`  | Defines memory attribute encodings                           |
| `SCTLR_EL1` | Controls system features, including MMU enable               |
| `VBAR_EL1`  | Holds the exception vector base address                      |

Let's understand each one.

## **3.9.1 TTBR0_EL1 — Translation Table Base Register 0**

TTBR stands for Translation Table Base Register.

The register contains the base address of a translation table.

In AArch64, TTBR0_EL1 is used for the lower virtual address region in the EL1 translation regime.

For a typical Linux ARM64 configuration:

- User-space addresses are translated through TTBR0_EL1.
- Kernel-space addresses are translated through TTBR1_EL1.

[docs.arduino.cc](https://docs.arduino.cc/pt/learn/programming/memory-guide/?utm_source=chatgpt.com)

For example:

```plaintext
User virtual address
        |
        v
    TTBR0_EL1
        |
        v
 User page tables
```

TTBR0_EL1 also contains an ASID field in applicable configurations.

ASID stands for Address Space Identifier.

ASIDs help the processor distinguish translations belonging to different address spaces.

This is useful when switching between processes because it can reduce the need to invalidate every cached translation on each context switch.

## **3.9.2 TTBR1_EL1 — Translation Table Base Register 1**

TTBR1_EL1 contains the base address of the upper virtual address translation tables.

In the typical ARM64 Linux virtual address layout:

```plaintext
Lower virtual address range
        |
        v
    TTBR0_EL1
        |
        v
    User space


Upper virtual address range
        |
        v
    TTBR1_EL1
        |
        v
    Kernel space
```

Why separate these?

Because Linux needs to manage:

- Independent user address spaces.
- Kernel address space.
- Kernel mappings that remain available across process switches.

The exact address split is determined by the configured translation regime.

### **What happens during a process switch?**

Suppose process A is running and the scheduler switches to process B.

Their user address spaces are different.

Linux updates the relevant user translation context, including the TTBR0_EL1 configuration as required.

The kernel mappings in TTBR1_EL1 generally remain common across processes.

This is one of the reasons the kernel can continue executing after a system call or exception from different processes.

## **3.9.3 TCR_EL1 — Translation Control Register**

This is one of the most important registers for ARM MMU configuration.

TCR_EL1 controls the translation regime.

It defines properties such as:

- Virtual address size.
- Translation granule size.
- Address-space configuration.
- Cacheability of translation-table walks.
- Shareability attributes.
- Physical address size configuration.

Some important fields include:

| Field       | Purpose                                  |
| ----------- | ---------------------------------------- |
| T0SZ        | Controls the size of the lower VA region |
| T1SZ        | Controls the size of the upper VA region |
| TG0         | Translation granule for lower VA region  |
| TG1         | Translation granule for upper VA region  |
| IPS         | Intermediate physical address size       |
| SH0 / SH1   | Shareability attributes                  |
| IRGN / ORGN | Translation-table walk cacheability      |

Let's understand T0SZ.

For a simple 48-bit lower virtual address configuration:

\\[ VA\ size=64-T0SZ \\]

Therefore:

\\[ 48=64-16 \\]

So:

```plaintext
T0SZ = 16
```

This is an illustrative configuration, not a universal Linux setting.

Similarly, T1SZ configures the upper virtual address region.

**Why should a BSP engineer care about TCR_EL1?**

Because the virtual address width and page-table configuration must match the translation regime expected by the kernel.

Incorrect configuration can result in translation faults or boot failures.

## **3.9.4 MAIR_EL1 — Memory Attribute Indirection Register**

Now let's discuss something very important for device drivers.

Not all memory behaves the same way.

Consider two types of memory:

1. Normal RAM.
2. Hardware peripheral registers.

Should both be accessed with exactly the same memory behaviour?

No.

Normal RAM is generally cacheable.

Peripheral registers often require Device memory attributes, with different access and ordering behaviour.

ARM uses memory attributes to define how memory accesses behave.

MAIR_EL1 defines attribute encodings that can be referenced by page-table descriptors.

[cache读写策略(write-back/through)与分配策略(allocate)\_cache allocate-CSDN博客](https://images.openai.com/static-rsc-4/ozEN05o23nM-oDluxvACrBv4nvoCesgqtHL8hOivySP5AeHrHPCISyznZsyktRq8y6P71_HbNW8w4auv5qn2ijIQn0kMq06cB2rIL3A_fvRA2e4ncIXkLnrumi32eBFg1Q62uwEGgfqWiyMnPo67AmquYnO8n4qPe2puY5Wr9_I?purpose=inline)

[blog.csdn.net](https://blog.csdn.net/cy413026/article/details/135980769?utm_source=chatgpt.com)

For example, conceptually:

| Memory type          | Typical purpose                 |
| -------------------- | ------------------------------- |
| Normal cacheable     | DDR RAM                         |
| Normal non-cacheable | Certain special memory mappings |
| Device memory        | Peripheral registers            |

MAIR_EL1 contains attribute fields, and page-table descriptors select the relevant attribute through an index.

For example:

```plaintext
Page-table descriptor
        |
        v
AttrIndx field
        |
        v
MAIR_EL1 attribute slot
        |
        v
Memory behaviour
```

This is important when Linux creates mappings for:

- Kernel RAM.
- Device registers.
- Special reserved regions.
- Other memory types.

We will later connect this to `ioremap()` and `ioremap_wc()`.

## **3.9.5 SCTLR_EL1 — System Control Register**

SCTLR_EL1 controls several system features at EL1.

One particularly important field is:

```plaintext
M
```

This bit controls whether the stage-1 MMU is enabled for the EL1 translation regime.

Conceptually:

```plaintext
SCTLR_EL1.M = 0
    MMU disabled

SCTLR_EL1.M = 1
    MMU enabled
```

Other fields control or influence features such as:

- Data cache enable.
- Instruction cache enable.
- Alignment checking.
- Other architectural behaviours.

Do not assume that changing the MMU enable bit alone is sufficient to enable memory translation.

The translation tables, registers, memory attributes, execution mappings and transition sequence must all be configured correctly.

# **3.10 What happens when Linux enables the ARM MMU?**

Now let's connect these registers to the Linux boot process.

Imagine an ARM64 board has powered on.

The bootloader loads the Linux kernel into memory and transfers control to it.

At this stage, Linux needs to establish its own execution environment.

One major responsibility is configuring memory translation.

A simplified conceptual sequence is:

## **MMU initialization sequence**

1. **Create initial translation tables**

   Establish the mappings needed for kernel execution.
2. **Configure translation attributes**

   Set up memory attribute definitions and translation controls.
3. **Configure TTBR registers**

   Point the processor to the translation table base addresses.
4. **Configure TCR_EL1**

   Establish the virtual address size, granule and other translation settings.
5. **Configure SCTLR_EL1**

   Enable the required MMU and cache functionality at the appropriate time.
6. **Continue execution using translated addresses**

   The processor operates with the configured virtual memory environment.

This is a conceptual sequence. Actual Linux ARM64 boot code has additional requirements, including cache maintenance, barriers, identity mappings and carefully arranged transitions.

### **What is an identity mapping?**

An identity mapping means:

```plaintext
Virtual address = Physical address
```

For example:

```plaintext
VA = 0x80000000
PA = 0x80000000
```

Why would Linux need this during early boot?

Because when the MMU is enabled, the CPU must be able to continue executing the instructions at the current location.

If the kernel is executing at one address and the newly configured translation maps that address somewhere else, execution could fail.

An identity mapping can help maintain execution continuity during the transition.

The kernel may also use other carefully arranged mappings for its early boot transition.

# **3.11 What is a page-table walk?**

We discussed this earlier, but now let's look at the actual hardware mechanism.

Suppose:

```plaintext
Virtual address = 0x0000000040001000
```

The TLB doesn't contain this translation.

The MMU must walk the page tables.

Assume a 4 KB granule and a four-level translation configuration.

[Grant H. - Super Hexagon: A Journey from EL0 to S-EL3](https://images.openai.com/static-rsc-4/A9skk8AvZBx61-Mmk9AGfpouao0c2V0pF8zpVLhGrM1AQbxWny9Cdq_h1f2JQYC1WIhZ_kxj_nUJ7LcgQJ5g_CLshFOznzQ9XGcvCoAF3-fJuJotexKhHBjBE3IJUhfN1M7oBWO2XZ5-VapUZmXTntA3Hm__be81K3qSc2S0Bd8?purpose=inline)

[hernan.de](https://hernan.de/blog/super-hexagon-a-journey-from-el0-to-s-el3/?utm_source=chatgpt.com)

The MMU:

1. Reads the translation table base from the appropriate TTBR register.
2. Extracts the Level 0 index from the virtual address.
3. Reads the corresponding Level 0 descriptor.
4. Follows the descriptor to the next-level table.
5. Extracts the Level 1 index.
6. Reads the Level 1 descriptor.
7. Repeats the process until a valid mapping descriptor is found.
8. Combines the physical page address with the page offset.

Where are these page tables stored?

**In physical memory.**

They are ordinary memory structures maintained by the Linux kernel, but the MMU interprets their descriptors according to the ARM architecture.

This means the MMU itself also needs to access memory to perform translation.

The processor's translation-table-walk hardware handles these accesses.

The translation information can then be cached in the TLB.

### **What if a page-table entry is invalid?**

The MMU may generate a translation fault.

The CPU takes an exception, and Linux's exception-handling code processes the fault.

Depending on the reason, Linux may:

- Allocate a physical page.
- Load a file-backed page.
- Establish a mapping.
- Handle copy-on-write.
- Reject the access and send a signal to the process.

This is the beginning of our later chapter on page faults.

# **3.12 What is the difference between MMU and IOMMU?**

This is particularly important for your future device-driver and DMA learning.

Both are address-translation hardware, but they serve different requesters.

**MMU**

[后端开发技术栈总结 - Wang-yi Blog](https://images.openai.com/static-rsc-4/72ZK4DKydhbMPjfY6RhdfQbCRNSXq_kzJ9nsHix_bOfMw6ZNe4YaNNwOJjUsGIj6PLi-QsxbXpNYP9kEAsYQveranjJxQuq99qoY0NCzNVLO_nusLNWS5fNhInBbjXT7xAMjURzj_7cU-CdgI3xIfmYBjCVkdg8ml_ZRAfC3ico?purpose=inline)

[fuyi-huang.github.io](https://fuyi-huang.github.io/2021/05/26/linux-backend.html?utm_source=chatgpt.com)

- Used for CPU memory accesses.
- Translates CPU virtual addresses.
- Uses CPU translation tables.
- Provides process memory protection.

**IOMMU**

[当DMA想“越狱”：IOMMU怎么硬核拦截？-CSDN博客](https://images.openai.com/static-rsc-4/rCOjU2aRpfX7ACLQJlqZKRe4cQy7XxqGk9gxyN1JWUG427UgGTAZ2hisfk-VPlBcJ4Cjc8rk_WMA2pr8pZJpzTgbAfTVozWGvFj8qpV7Xr22dgEXV3dBJseC3hl0ardRnqjnFR8iw8bplA4Jk9v7iDMAnYlU8xHkDUMutCkpW1A?purpose=inline)

[blog.csdn.net](https://blog.csdn.net/ShuShengTuM/article/details/149206987?utm_source=chatgpt.com)

- Used for device memory accesses.
- Translates device-visible I/O virtual addresses.
- Uses I/O translation structures.
- Can isolate DMA-capable devices from unauthorized memory.

For example, consider a USB controller.

The CPU may access a buffer through a kernel virtual address.

The USB controller may access the same buffer using a DMA address.

These addresses are not necessarily identical.

When an IOMMU is present and enabled for that device, the IOMMU may translate the device's I/O virtual address to a physical address.

This is one of the reasons Linux provides the DMA API rather than expecting drivers to invent physical addresses themselves.

We will explore this in Chapter 12.

# **3.13 Where does this happen in Linux kernel source code?**

Now let's connect the architecture we studied to actual Linux kernel source code.

For ARM64, the important source directories are:

```plaintext
linux/
 |
 +-- arch/
 |    |
 |    +-- arm64/
 |         |
 |         +-- mm/
 |         |    |
 |         |    +-- mmu.c
 |         |    +-- fault.c
 |         |    +-- init.c
 |         |
 |         +-- kernel/
 |         |
 |         +-- include/
 |              |
 |              +-- asm/
 |
 +-- mm/
      |
      +-- memory.c
      +-- mmap.c
      +-- page_alloc.c
      +-- vmalloc.c
```

Here are the important areas to investigate:

| File                               | What to investigate                              |
| ---------------------------------- | ------------------------------------------------ |
| `arch/arm64/mm/mmu.c`              | ARM64 kernel mappings and MMU setup              |
| `arch/arm64/mm/fault.c`            | ARM64 exception and page-fault handling          |
| `arch/arm64/mm/init.c`             | ARM64 memory initialization                      |
| `arch/arm64/kernel/head.S`         | Early ARM64 kernel boot and MMU transition       |
| `arch/arm64/include/asm/pgtable.h` | ARM64 page-table definitions                     |
| `arch/arm64/include/asm/mmu.h`     | ARM64 MMU-related definitions                    |
| `mm/memory.c`                      | Generic virtual memory and page-table management |
| `mm/page_alloc.c`                  | Physical page allocation                         |

You can inspect these files in a Linux source tree.

For example:

```bash
grep -n "TTBR0_EL1" arch/arm64/mm/*.c
grep -n "TCR_EL1" arch/arm64/mm/*.c
grep -n "SCTLR_EL1" arch/arm64/mm/*.c
```

Also search for the ARM64 page-table definitions:

```bash
grep -n "pte_t\|pmd_t\|pud_t\|pgd_t" \
    arch/arm64/include/asm/pgtable.h
```

A useful learning exercise is to find where Linux writes to TTBR, TCR and SCTLR registers.

Remember that the architecture-specific code handles ARM hardware details, while the generic `mm/` subsystem handles much of the common memory-management logic.

This separation is a very important Linux kernel design concept.

# **3.14 Practical experiments on an ARM64 Linux system**

You can perform these experiments on an Android device with suitable access, an ARM64 development board or an ARM64 Linux machine.

### **Experiment 1: Check processor architecture**

```bash
uname -m
```

Expected output on a typical 64-bit ARM Linux system:

```plaintext
aarch64
```

### **Experiment 2: Check page size**

```bash
getconf PAGE_SIZE
```

Possible output:

```plaintext
4096
```

### **Experiment 3: Check virtual memory information**

```bash
cat /proc/meminfo
```

This provides information about RAM usage and memory-management statistics.

### **Experiment 4: Inspect a process memory map**

```bash
cat /proc/self/maps
```

You will see mappings belonging to the current process.

For example:

```plaintext
00400000-00452000 r-xp ...
00651000-00653000 rw-p ...
7f000000-7f100000 rw-p ...
```

These are virtual address ranges.

Linux maintains the corresponding page-table mappings.

### **Experiment 5: Check kernel configuration**

If your kernel configuration is available:

```bash
grep CONFIG_ARM64_ arch/arm64/configs/* 2>/dev/null
```

Look for the page-size configuration options we discussed.

Note that reading privileged ARM system registers directly from EL0 is generally not permitted. For deeper register-level experiments, use kernel code or appropriate privileged debugging facilities.

# **3.15 Complete ARM memory architecture — Final picture**

Let's connect everything one final time.

[\[mmu/cache\]-ARMV8-aarch64的虚拟内存介绍-概念扫盲 - 极术社区 - 连接开发者与智能计算生态](https://images.openai.com/static-rsc-4/pAHOZ7pyND-wXDZWXeUEkcO_Vjv2uj0lmVzWqZrRq0TDGod_B_cAFIpIMfmKSAJdMyvhCtcVyAQcpbxcGcAcc75d8awC_hjUEF2rBo7mwmsx2Mfhd1cpK0gIY4co5_wNpTrlxJvLs0gFaqqRFFHaVpioXX8VpTT7a-G_2vKsTR0?purpose=inline)

[aijishu.com](https://aijishu.com/a/1060000000455820?utm_source=chatgpt.com)

Imagine a user application running on an ARM64 Linux system.

It requests data from memory.

The overall flow is:

1. Application executes at EL0.
2. CPU generates a virtual address.
3. The MMU performs address translation.
4. The TLB supplies the translation if it is cached.
5. Otherwise, the translation-table-walk hardware consults page tables.
6. Linux has previously established and manages these page tables.
7. The translated address is used by the memory system.
8. Cache hierarchy handles the access.
9. If required, the request travels through the SoC interconnect.
10. The memory controller and DDR PHY coordinate access to physical DRAM.

This is the foundation on which Linux memory management operates.

# **3.16 Chapter 03 — Knowledge check**

Let's test your understanding.

**ARM architecture quiz**

0/7 answered

**1. At which exception level does a typical ARM64 Linux kernel execute?**

EL0

EL1

EL2

EL3

**2. What is the primary responsibility of the ARM MMU?**

Allocate physical RAM

Translate virtual addresses and enforce permissions

Schedule DDR refresh

**3. What is the purpose of TTBR0_EL1?**

Configure DDR frequency

Hold the lower translation table base

Enable the CPU cache

**4. What does the TLB store?**

Application instructions

Cached address translations

DRAM refresh commands

**5. Is a TLB miss necessarily a page fault?**

Yes

No

**6. What does MAIR_EL1 configure?**

Memory attribute encodings

CPU scheduling

DRAM capacity

**7. Which register contains the EL1 MMU enable bit?**

TTBR0_EL1

MAIR_EL1

SCTLR_EL1

Submit answers

# **Next chapter — Chapter 04: Linux Memory Architecture**

Next chapter in roadmap

We have now studied the hardware side of memory management.

The next question is:

**How does Linux organize and manage memory using the hardware we just learned?**

We will explore:

1. Linux virtual address space.
2. User-space versus kernel-space address space.
3. Linux ARM64 virtual memory layout.
4. How physical RAM is represented inside Linux.
5. `struct page` and `struct mm_struct`.
6. What are PGD, P4D, PUD, PMD and PTE?
7. How Linux represents page tables in software.
8. How kernel virtual addresses differ from user virtual addresses.
9. Direct mapping and `vmalloc` address space.
10. How Linux connects its generic memory-management subsystem to the ARM64 MMU.

One especially important subject will be understanding the relationship between:

- `struct page`
- `struct mm_struct`
- `pgd_t`
- `pte_t`

These are fundamental structures you will encounter repeatedly while reading Linux kernel memory-management source code.

**Our learning progress**

Chapters completed

**3 / 12**

01 · Computer Memory Architecture

02 · How CPU Accesses Memory

03 · ARM Memory Architecture

04 · Linux Memory Architecture

Next

**When you're ready, say:**

"Start Chapter 04 — Linux Memory Architecture."

We will now move from understanding ARM hardware to understanding how the Linux kernel actually manages memory.
