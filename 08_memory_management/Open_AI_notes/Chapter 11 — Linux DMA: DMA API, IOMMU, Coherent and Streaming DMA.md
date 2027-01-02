# **Chapter 11 — Linux DMA: DMA API, IOMMU, Coherent and Streaming DMA**

This is one of the most important chapters for a Linux kernel and BSP engineer.

Think about a practical device in an ARM64 Android system: a camera, USB controller, display controller, audio device or network interface.

These devices need to transfer data between hardware and system memory. They often do this without asking the CPU to copy every byte.

That mechanism is called **Direct Memory Access (DMA)**.

In this chapter, we will connect the memory-management concepts from Chapters 06–10 to real hardware data transfers.

By the end, you should understand:

- Why devices use DMA.
- How a device accesses RAM.
- Why CPU physical addresses and DMA addresses can differ.
- Coherent versus streaming DMA.
- The Linux DMA API.
- How an IOMMU translates device addresses.
- Scatter-gather DMA.
- Cache coherency on ARM64 SoCs.
- How to implement DMA in a practical device driver.

## **Chapter roadmap**

1. What is DMA, and why do devices need it?
2. CPU-driven transfer versus DMA transfer.
3. The complete hardware path: device to RAM.
4. CPU virtual, CPU physical and DMA addresses.
5. DMA masks and device capabilities.
6. Coherent DMA allocation.
7. Streaming DMA mapping and synchronization.
8. IOMMU and IOVA translation.
9. Scatter-gather DMA.
10. DMA in ARM64 SoCs.
11. Writing a DMA-based driver.
12. Debugging DMA problems.
13. Common DMA mistakes.
14. Knowledge check.

# **1. What is DMA?**

DMA stands for **Direct Memory Access**.

It is a mechanism that allows a hardware device to transfer data to or from system memory without requiring the CPU to copy every byte.

For example, imagine a USB controller receiving data from a USB device.

Without DMA, the CPU might have to repeatedly read data from the controller's registers and write it into RAM.

With DMA, the controller can transfer data directly to a memory buffer after the CPU configures the transfer.

[What is zero-copy? :: fati.dev](https://images.openai.com/static-rsc-4/9hkvKl1G4ihptrPA8PNwu-kJTubFWEbbW_7Fzz0qHjYLr6Wcdc0kkii9B5r2Iz3Fdq2_OHhCZOA_UgDbShJ-iUbNkkkqLX2bPYw2rbxvLgBVW98E-x2bYYkTVjKV_ser0AmRZC6EE8CVwM_p1iz5G0n6CTKwKf16ivn5Kzla8EE?purpose=inline)

[fati.dev](https://fati.dev/blog/what-is-zero-copy/?utm_source=chatgpt.com)

### **1.1 A simple example**

Suppose a USB device sends 4 KB of data.

The destination buffer is in RAM.

The CPU configures the USB controller with information such as:

- Where the buffer is located from the device's perspective.
- How much data to transfer.
- What operation to perform.
- Which descriptor or transfer request to process.

The USB controller then transfers the data into RAM using DMA.

```plaintext
          CPU
           |
           | Configure DMA transfer
           v
     USB Controller
           |
           | DMA write
           v
       System RAM
           |
           | Completion interrupt
           v
          CPU
```

The CPU is still involved in setting up and managing the transfer. DMA simply avoids making the CPU perform the actual bulk data movement.

**Important:** DMA does not mean the CPU is completely uninvolved.

The CPU usually:

1. Allocates or prepares a buffer.
2. Maps it for the device.
3. Programs the device with the DMA address.
4. Starts the transfer.
5. Handles completion or error interrupts.
6. Synchronizes or unmaps the buffer as required.

# **2. CPU-driven transfer versus DMA transfer**

Let's compare two approaches.

## **2.1 CPU-driven transfer**

Suppose a device exposes a data register.

The CPU might repeatedly read the register:

```c
for (i = 0; i < 4096; i++)
    buffer[i] = readb(device_data_register);
```

Conceptually:

```plaintext
Device register
      |
      | CPU reads
      v
    CPU
      |
      | CPU writes
      v
     RAM
```

The CPU performs the data movement.

This can be appropriate for small transfers or devices without DMA support, but it consumes CPU time.

## **2.2 DMA transfer**

With DMA:

```plaintext
Device
   |
   | DMA transaction
   v
System RAM
```

The CPU configures the transfer and handles completion.

The hardware performs the bulk data movement.

| Feature              | CPU-driven transfer           | DMA transfer                    |
| -------------------- | ----------------------------- | ------------------------------- |
| Who moves bulk data? | CPU                           | DMA-capable device/controller   |
| CPU workload         | Higher for large transfers    | Lower for bulk movement         |
| Setup required       | Usually simpler               | DMA buffer and descriptor setup |
| Hardware support     | Basic I/O support             | DMA capability required         |
| Typical use          | Small register/data transfers | Network, USB, camera, storage   |

## **2.3 Does every device have a separate DMA controller?**

No.

Depending on the SoC architecture, DMA can be performed by:

- A device's own DMA engine.
- A shared system DMA controller.
- A peripheral controller with integrated DMA functionality.

For example:

```plaintext
ARM64 SoC
|
+-- CPU cluster
|
+-- DDR controller
|
+-- USB controller with DMA
|
+-- Ethernet MAC with DMA
|
+-- Camera interface with DMA
|
+-- Display controller
|
+-- System DMA controller
|
+-- IOMMU / SMMU
```

A USB controller may have its own DMA engine that fetches transfer descriptors and moves data.

A separate system DMA controller can instead perform transfers on behalf of peripherals that use it.

# **3. The complete hardware path: device to RAM**

Let's trace a real hardware event.

Assume:

- Host: ARM64 Android SoC.
- Peripheral: USB keyboard.
- Controller: USB host controller.
- Buffer: RAM buffer prepared by the USB driver.

The simplified event sequence is:

```plaintext
USB keyboard
     |
     | USB data packet
     v
USB host controller
     |
     | Controller receives packet
     |
     | DMA write
     v
SoC interconnect
     |
     v
IOMMU / SMMU (if enabled)
     |
     v
Memory controller
     |
     v
DDR RAM
     |
     | Completion event / interrupt
     v
CPU
     |
     v
USB host controller driver
     |
     v
USB core
     |
     v
HID driver
     |
     v
Linux input subsystem
```

This is a simplified conceptual path. The precise placement of the IOMMU, interconnect and DMA engine depends on the SoC.

### **3.1 What does the CPU do?**

Before the USB controller receives the data, the driver or USB core prepares a transfer request.

The controller needs to know where to put the received data.

The driver uses the DMA API to obtain a DMA address suitable for that device.

The controller is programmed with the appropriate descriptors and DMA addresses.

### **3.2 What does the device do?**

The controller receives the USB packet and writes the payload into the destination buffer.

It does not need the CPU to copy the payload byte by byte.

### **3.3 What happens after the transfer?**

The controller reports completion, commonly through an interrupt.

The host controller driver processes the completion and passes the received data through the USB subsystem.

For a keyboard, the HID driver eventually interprets the report and sends input events to the Linux input subsystem.

The DMA transfer is only one part of the complete USB software stack.

# **4. Three addresses you must never confuse**

This is probably the most important concept in the entire DMA chapter.

When working with DMA, you may encounter three different addresses:

1. CPU virtual address.
2. CPU physical address.
3. DMA address.

They are not necessarily equal.

## **4.1 CPU virtual address**

This is the address the CPU uses when executing kernel code.

For example:

```c
void *buffer;

buffer = kmalloc(4096, GFP_KERNEL);
```

`buffer` is a kernel virtual address.

The CPU uses the MMU to translate it into a physical address.

## **4.2 CPU physical address**

This is the physical address of the RAM location.

For example:

```plaintext
CPU virtual address: 0xffff800012340000
CPU physical address: 0x0000000081234000
```

The MMU performs this translation.

## **4.3 DMA address**

This is the address that the device uses when performing DMA.

For example:

```plaintext
CPU virtual address: 0xffff800012340000
CPU physical address: 0x0000000081234000
DMA address:          0x0000000040000000
```

Why can the DMA address be different?

Because the device may access memory through an IOMMU, or the platform may have bus-address translation.

The DMA API handles this translation.

### **4.4 Visualize the three addresses**

**Kernel driver**

## **CPU virtual address**

Pointer used by CPU code

CPU MMU translation

**System RAM**

## **CPU physical address**

Physical location of memory

DMA mapping / bus translation / IOMMU

**DMA-capable device**

## **DMA address**

Address programmed into device descriptors/registers

The CPU and device may therefore use different addresses to refer to the same memory.

### **4.5 Why not just give the physical address to the device?**

Because the device might not be able to address the entire physical memory space.

For example:

- The CPU physical address may be 64-bit.
- The device may only support 32-bit DMA addresses.
- The IOMMU may provide a translated I/O virtual address.
- The SoC may have bus address offsets or restricted DMA windows.

Therefore, use the DMA API instead of guessing the device address.

# **5. DMA masks and device capabilities**

A DMA mask tells Linux which DMA addresses a device can use.

For example, a device with a 32-bit DMA address capability can address:

\\[ 0 \leq DMA\ address \leq 2^{32}-1 \\]

That is a 4 GiB address space.

A 64-bit-capable device can address a much larger range, assuming the device and platform support it.

## **5.1 Setting the DMA mask**

In a driver, you may see:

```c
ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
if (ret)
    return ret;
```

This tells the DMA subsystem that the device supports 32-bit addressing for both streaming and coherent DMA.

If the device supports different widths for streaming and coherent DMA, the driver can configure them separately:

```c
ret = dma_set_mask(dev, DMA_BIT_MASK(64));
if (ret)
    return ret;

ret = dma_set_coherent_mask(dev, DMA_BIT_MASK(32));
if (ret)
    return ret;
```

The exact choice must come from the device's hardware specification and platform capabilities.

### **5.2 Why is this necessary?**

Imagine:

```plaintext
RAM physical address = 0x0000000180000000
```

This address is above the 4 GiB boundary.

A device supporting only 32-bit DMA cannot directly use that address.

Linux may need to allocate or map memory within a suitable address range, potentially using a bounce buffer or IOMMU translation where supported.

The driver should not attempt to solve this by truncating the address.

**Never cast a&#x20;**`dma_addr_t`**&#x20;to a 32-bit integer unless the device specification and configured DMA mask guarantee that the value fits.**

# **6. Coherent DMA**

Now let's study the first major DMA allocation model.

The Linux API is:

```c
dma_alloc_coherent()
```

It allocates a DMA buffer and returns two addresses:

- A CPU address.
- A DMA address.

Simplified prototype:

```c
void *dma_alloc_coherent(struct device *dev,
                         size_t size,
                         dma_addr_t *dma_handle,
                         gfp_t gfp);
```

Example:

```c
void *cpu_addr;
dma_addr_t dma_addr;

cpu_addr = dma_alloc_coherent(dev,
                              4096,
                              &dma_addr,
                              GFP_KERNEL);

if (!cpu_addr)
    return -ENOMEM;
```

Now:

```plaintext
cpu_addr  -> CPU uses this pointer
dma_addr  -> Device uses this address
```

Both refer to the same DMA allocation.

## **6.1 What does coherent mean?**

Coherent DMA memory provides a coherent view of memory between the CPU and device, according to the platform's DMA implementation.

The CPU and device do not need the usual streaming-DMA cache ownership synchronization operations for this allocation.

However, coherent does **not** mean that CPU and device can safely update the same data simultaneously without coordination.

You still need correct ordering and synchronization.

For example, suppose the CPU prepares a descriptor:

```c
desc->buffer_addr = dma_addr;
desc->length = 4096;
desc->status = DESC_READY;
```

The CPU must ensure that descriptor fields become visible before it tells the device to process the descriptor.

Linux provides ordering primitives such as:

```c
dma_wmb();
```

A typical conceptual sequence is:

```c
desc->buffer_addr = dma_addr;
desc->length = 4096;

dma_wmb();

/* Now notify the device */
writel(DOORBELL, regs + DOORBELL_REG);
```

The correct ordering primitive and exact sequence depend on the hardware descriptor protocol.

## **6.2 How do you free coherent memory?**

Use the matching DMA API:

```c
dma_free_coherent(dev,
                  4096,
                  cpu_addr,
                  dma_addr);
```

Do not use:

```c
kfree(cpu_addr);
```

or:

```c
vfree(cpu_addr);
```

The allocation and free APIs must match.

## **6.3 What is coherent DMA commonly used for?**

Typical examples:

- DMA descriptor rings.
- Command structures.
- Control queues.
- Small shared data structures.
- Buffers that need persistent CPU/device visibility.

Some devices also use coherent allocations for payload buffers, but the right choice depends on workload and platform.

## **6.4 Does coherent mean physically contiguous?**

The DMA API gives the device a valid DMA address range for the requested allocation, according to the device's DMA constraints and the platform implementation.

Do not infer the CPU physical address from the DMA address.

Also, do not assume that every DMA allocation maps to a simple physically contiguous RAM range visible in the CPU physical address space. IOMMU and platform implementations can change the relationship.

# **7. Streaming DMA**

Now let's study the other major model.

Streaming DMA is generally used for data buffers that are transferred between the CPU and device.

Examples:

- Network packet buffers.
- USB transfer buffers.
- Storage data buffers.
- Camera frame buffers.

The key concept is **ownership**.

At a given point in the transfer, either the CPU or the device is expected to own the buffer for access.

The driver must follow the DMA mapping and synchronization rules.

## **7.1 Mapping a single buffer**

The API is:

```c
dma_map_single()
```

Simplified prototype:

```c
dma_addr_t dma_map_single(struct device *dev,
                          void *cpu_addr,
                          size_t size,
                          enum dma_data_direction direction);
```

Example:

```c
dma_addr_t dma_addr;

dma_addr = dma_map_single(dev,
                          buffer,
                          4096,
                          DMA_TO_DEVICE);

if (dma_mapping_error(dev, dma_addr))
    return -EIO;
```

Now the device can use `dma_addr` for the mapped region.

### **7.2 DMA direction**

The direction is from the device's point of view.

| Direction           | Meaning                                                  |
| ------------------- | -------------------------------------------------------- |
| `DMA_TO_DEVICE`     | Data goes from memory to device                          |
| `DMA_FROM_DEVICE`   | Data goes from device to memory                          |
| `DMA_BIDIRECTIONAL` | Both directions                                          |
| `DMA_NONE`          | Not a valid normal mapping direction for a data transfer |

This is a common source of mistakes.

For example, when a USB controller receives data from a keyboard and writes it into RAM, the direction is generally:

```c
DMA_FROM_DEVICE
```

When the controller reads a buffer from RAM to transmit data, the direction is generally:

```c
DMA_TO_DEVICE
```

## **7.3 Unmapping**

After the device finishes using a streaming-mapped buffer, unmap it:

```c
dma_unmap_single(dev,
                 dma_addr,
                 4096,
                 DMA_TO_DEVICE);
```

Use the same size and direction that were used when mapping.

## **7.4 Full streaming DMA sequence**

**CPU sends data to a device**

1. **CPU prepares buffer**

   The CPU writes data into the buffer.
2. **Map buffer**

   Call `dma_map_single(..., DMA_TO_DEVICE)`.
3. **Program device**

   Put the returned DMA address into the device descriptor or register.
4. **Device reads buffer**

   Hardware transfers data from RAM to the device.
5. **Transfer completes**

   Driver handles completion.
6. **Unmap buffer**

   Call `dma_unmap_single()` when the mapping is no longer needed.

For a receive operation, the ownership flow is reversed: the driver prepares the buffer for the device, maps it with `DMA_FROM_DEVICE`, gives the DMA address to the device, and after completion regains CPU access by unmapping or synchronizing.

## **7.5 Reusing a streaming mapping**

Sometimes a driver keeps a buffer mapped for multiple transfers.

In that case, use:

```c
dma_sync_single_for_cpu()
dma_sync_single_for_device()
```

For example, a receive buffer may be reused:

```c
/* Device has completed writing the buffer. */
dma_sync_single_for_cpu(dev,
                        dma_addr,
                        size,
                        DMA_FROM_DEVICE);

/* CPU processes received data. */

/* Prepare the buffer for the next device write. */
dma_sync_single_for_device(dev,
                           dma_addr,
                           size,
                           DMA_FROM_DEVICE);
```

The exact sequence depends on the ownership transitions and whether the mapping is persistent.

Do not call these synchronization functions randomly. They are part of a defined ownership protocol.

# **8. Why do we need cache synchronization?**

This is particularly important in ARM64 embedded systems.

Let's understand the problem.

Modern CPUs have caches:

```plaintext
CPU
 |
 +-- L1 cache
 |
 +-- L2 cache
 |
 +-- L3 cache (if present)
 |
 v
DDR RAM
```

Suppose the CPU writes data into a buffer.

The new data may exist in CPU cache and not yet be visible in RAM.

Now imagine a DMA-capable device reads that buffer directly from RAM.

What happens if the cache and RAM contain different values?

The device might read stale data.

Similarly, after a device writes data into RAM, the CPU might still have an older copy in its cache.

This is a cache-coherency problem.

## **8.1 CPU writes, device reads**

Suppose the CPU wants to transmit a packet.

```plaintext
CPU writes packet
       |
       v
CPU cache updated
       |
       v
RAM may contain older data
       |
       v
Device reads RAM
```

On a non-coherent platform, the device might read stale data unless the DMA mapping operation performs the required cache maintenance.

The DMA API handles the platform-specific work.

For streaming DMA, `dma_map_single()` prepares the buffer for the device.

## **8.2 Device writes, CPU reads**

Now suppose a camera controller writes a frame into RAM.

```plaintext
Camera DMA
    |
    v
RAM updated
    |
    v
CPU cache may contain old data
    |
    v
CPU reads stale data
```

The driver must perform the required synchronization before the CPU reads the buffer.

For example:

```c
dma_sync_single_for_cpu(dev,
                        dma_addr,
                        size,
                        DMA_FROM_DEVICE);
```

## **8.3 Coherent versus non-coherent hardware**

Some ARM64 SoCs provide hardware cache coherency between CPUs and certain DMA-capable devices.

Other devices may be non-coherent.

Some systems have a mixture:

```plaintext
ARM64 SoC
|
+-- CPU cluster
|     |
|     +-- CPU caches
|
+-- Coherent interconnect
|
+-- Coherent DMA devices
|
+-- Non-coherent DMA devices
|
+-- DDR controller
```

A coherent interconnect may allow a device to participate in the cache-coherency protocol.

But not every peripheral necessarily participates.

**Do not assume that because the CPU is ARM64, all DMA devices are cache-coherent.**

The device tree, platform firmware, architecture configuration and DMA subsystem determine the appropriate behavior.

## **8.4 The most important rule**

Use the Linux DMA API.

Do not manually flush or invalidate CPU caches using architecture-specific cache operations in an ordinary driver unless you are implementing a specialized architecture/platform facility and know exactly what is required.

The DMA API is the portable interface.

# **9. IOMMU — Input/Output Memory Management Unit**

Now we come to another extremely important topic.

You already understand the CPU MMU from Chapters 02 and 03.

The CPU MMU translates CPU virtual addresses into CPU physical addresses.

An IOMMU performs a similar translation for devices.

On ARM systems, the IOMMU is commonly called an **SMMU** (System Memory Management Unit).

## **9.1 Without an IOMMU**

Suppose a device is given a DMA address that directly corresponds to a physical memory location.

```plaintext
Device
   |
   | DMA address
   v
SoC interconnect
   |
   v
Physical RAM
```

The device may need to access a physical address that fits its DMA addressing capabilities.

This can be restrictive.

## **9.2 With an IOMMU**

The device uses an I/O virtual address, often called an IOVA.

The IOMMU translates the IOVA to a physical address.

```plaintext
Device
   |
   | IOVA / DMA address
   v
IOMMU / SMMU
   |
   | Page-table translation
   v
Physical RAM
```

Example:

```plaintext
Device DMA address: 0x40000000
             |
             v
        IOMMU / SMMU
             |
             v
Physical address:   0x81234000
```

These are example addresses. The actual translation is managed by the IOMMU subsystem and its page tables.

## **9.3 CPU MMU versus IOMMU**

| Feature            | CPU MMU                               | IOMMU                                   |
| ------------------ | ------------------------------------- | --------------------------------------- |
| Used by            | CPU                                   | DMA-capable devices                     |
| Input address      | CPU virtual address                   | IOVA / DMA address                      |
| Output address     | CPU physical address                  | Physical address                        |
| Translation tables | CPU page tables                       | IOMMU page tables                       |
| Main purpose       | Process and kernel memory translation | Device memory translation and isolation |

## **9.4 Why do we need an IOMMU?**

There are several important reasons.

### **Reason 1: Device address limitations**

A device might only support a limited DMA address width.

An IOMMU can provide a suitable IOVA even when the physical memory is outside the device's directly addressable range.

### **Reason 2: Memory isolation**

Suppose a buggy device tries to DMA into an unrelated memory region.

Without suitable isolation, this could corrupt system memory.

With an IOMMU, the device can be restricted to the memory regions mapped into its IOMMU domain.

### **Reason 3: Scatter-gather simplification**

Suppose a buffer consists of physically scattered pages.

The IOMMU can map those pages into a contiguous IOVA range.

The device can then access the buffer as one contiguous DMA address range, if the mapping and device requirements allow it.

### **Reason 4: Virtualization**

IOMMU technology is important for assigning devices to virtual machines while controlling which memory they can access.

## **9.5 ARM64 SMMU architecture**

[Over The Air: Exploiting Broadcom’s Wi-Fi Stack (Part 2) - Project Zero](https://images.openai.com/static-rsc-4/fIyMMxNzfZ0kH-8vKyXWFZIOgmSOt0Cj20qJN36Mz8DyikXz0xG1UoLOgzw6PxsPatFP_Ng2Oggyw7Q7GH_YE_NYV6xepTFp39qL3mYsC-TV92SKCPsoaAId_ngqAYd83bBRUjLv3Ek-LqQAsorHMiyihnzmrd0Dr2IGo_R6PGw?purpose=inline)

[projectzero.google](https://projectzero.google/2017/04/over-air-exploiting-broadcoms-wi-fi_11.html?utm_source=chatgpt.com)

On ARM SoCs, the SMMU commonly uses information such as:

- Stream ID: identifies a device or stream.
- Context or translation configuration: selects translation settings.
- IOVA: device-visible address.
- Translation tables: describe the mappings.
- Physical address: destination in system memory.

A simplified path:

```plaintext
USB Controller
     |
     | DMA request
     | Stream ID + IOVA
     v
ARM SMMU
     |
     | Translate IOVA
     v
Physical address
     |
     v
DDR RAM
```

The Stream ID helps the SMMU determine which translation context and permissions apply.

Exact SMMU configuration depends on the hardware generation and firmware/platform setup.

## **9.6 Does the driver manually program the IOMMU?**

Usually not.

A normal Linux device driver uses the DMA API:

```c
dma_map_single()
dma_alloc_coherent()
dma_map_sg()
```

The DMA subsystem and IOMMU integration handle the mapping.

The driver should use the returned DMA address.

It should not try to construct an IOVA or directly modify IOMMU page tables.

# **10. Scatter-gather DMA**

Now let's understand a practical memory-allocation problem.

Suppose a device needs to transfer 64 KB.

But the physical memory available to the kernel is scattered.

For example:

```plaintext
Physical memory:

Page 0 -> PFN 100
Page 1 -> PFN 500
Page 2 -> PFN 900
Page 3 -> PFN 1200
```

These pages are not physically contiguous.

Can the device still use them?

Yes, if the device supports scatter-gather DMA, or if an IOMMU can provide a suitable contiguous IOVA mapping.

## **10.1 What is scatter-gather?**

Scatter-gather means a transfer is described using multiple memory segments rather than requiring one physically contiguous buffer.

Conceptually:

```plaintext
SG table
|
+-- Entry 0 -> Physical page 100
|
+-- Entry 1 -> Physical page 500
|
+-- Entry 2 -> Physical page 900
|
+-- Entry 3 -> Physical page 1200
```

The device can process the segments according to its descriptor format.

## **10.2 Linux scatterlist**

Linux provides:

```c
struct scatterlist
```

The driver creates a scatterlist describing the memory segments.

Then it maps the list for DMA:

```c
int dma_map_sg(struct device *dev,
               struct scatterlist *sg,
               int nents,
               enum dma_data_direction direction);
```

A simplified usage:

```c
int mapped_nents;

mapped_nents = dma_map_sg(dev,
                          sg,
                          original_nents,
                          DMA_TO_DEVICE);

if (mapped_nents == 0)
    return -EIO;
```

The returned value is the number of DMA segments after mapping.

This may be smaller than the original number of entries because the DMA layer may merge adjacent segments.

## **10.3 Important: use the mapped entry count**

After mapping, iterate over the DMA segments using the mapped count.

Conceptually:

```c
for_each_sg(sg, s, mapped_nents, i) {
    dma_addr_t addr = sg_dma_address(s);
    unsigned int len = sg_dma_len(s);

    /* Program device descriptor using addr and len */
}
```

When finished:

```c
dma_unmap_sg(dev,
             sg,
             original_nents,
             DMA_TO_DEVICE);
```

Notice the difference:

- Use `mapped_nents` to process the mapped DMA segments.
- Use `original_nents` when calling `dma_unmap_sg()`.

This is a very important DMA API rule.

## **10.4 Why is scatter-gather useful?**

It avoids requiring one large physically contiguous allocation.

That can reduce allocation pressure and external-fragmentation problems.

This connects directly to Chapter 06 — the buddy allocator.

A device with scatter-gather support can use multiple pages even when the buddy allocator cannot provide a single large contiguous block.

# **11. DMA in ARM64 SoCs — hardware and software together**

Let's connect all the components.

Imagine an ARM64 Android board containing:

- ARM CPU cluster.
- DDR RAM.
- USB host controller.
- System interconnect.
- SMMU.
- USB device.

[ARMv9的RME安全架构介绍_arm rme-CSDN博客](https://images.openai.com/static-rsc-4/ON-sAzIasfnYXRIJ52jTCtpUfUrJ-EeHGpu2tCX9X2CFD6e4kSo8wPrbJ8LuciTlzDIL-eVKI4Y9kZDls2EmkfhYvphZaSLfyJ9o9TaKldyAJBBnG8F458msM9PWvxK4x0rZT6_3_eCKHICLXCdgMvWbAwjRwLdglco4ykzZWuo?purpose=inline)

[blog.csdn.net](https://blog.csdn.net/yuxiaochen99/article/details/132814373?utm_source=chatgpt.com)

## **11.1 Hardware components**

| Component      | Responsibility                               |
| -------------- | -------------------------------------------- |
| CPU            | Configures and manages transfers             |
| CPU MMU        | Translates CPU virtual addresses             |
| CPU caches     | Cache data used by CPU                       |
| USB controller | Performs USB transfers and DMA               |
| Interconnect   | Carries memory transactions                  |
| SMMU           | Translates and controls device DMA addresses |
| DDR controller | Manages access to DRAM                       |
| DDR            | Stores the actual buffer data                |

## **11.2 Software components**

| Software component             | Responsibility                                |
| ------------------------------ | --------------------------------------------- |
| Device driver                  | Prepares and manages DMA buffers              |
| DMA API                        | Provides portable allocation and mapping      |
| DMA subsystem                  | Handles platform DMA operations               |
| IOMMU subsystem                | Manages IOMMU mappings when used              |
| Interrupt handler              | Processes transfer completion                 |
| Workqueue/tasklet/threaded IRQ | Performs deferred processing when appropriate |

## **11.3 Full data-transfer sequence**

Let's trace a device-to-memory transfer.

```plaintext
STEP 1
Driver allocates/prepares buffer
        |
        v
STEP 2
Driver maps buffer using DMA API
        |
        v
STEP 3
DMA API returns dma_addr_t
        |
        v
STEP 4
Driver puts DMA address into descriptor
        |
        v
STEP 5
Driver programs device and starts transfer
        |
        v
STEP 6
Device writes data through DMA
        |
        v
STEP 7
SMMU translates IOVA if applicable
        |
        v
STEP 8
Data reaches physical RAM
        |
        v
STEP 9
Device signals completion
        |
        v
STEP 10
Driver handles completion
        |
        v
STEP 11
Driver synchronizes/unmaps as required
        |
        v
STEP 12
CPU processes received data
```

This is the hardware/software relationship you need to understand when debugging DMA in a BSP.

# **12. Writing a DMA-based Linux device driver**

Let's put these concepts together in a practical driver example.

Imagine we have a simple platform device with:

- A DMA-capable hardware engine.
- A source/destination buffer in RAM.
- A register that accepts a DMA address.
- A register to start a transfer.
- An interrupt when the transfer completes.

We will implement the software side of the transfer.

The register offsets below are illustrative. They are not registers from a particular commercial SoC.

## **12.1 Hardware register model**

Assume the hardware has these registers:

| Register     | Purpose               |
| ------------ | --------------------- |
| `DMA_ADDR`   | DMA address of buffer |
| `DMA_LEN`    | Transfer length       |
| `DMA_CTRL`   | Start transfer        |
| `DMA_STATUS` | Completion status     |

Conceptual hardware:

```plaintext
              DMA Engine
                  |
        +---------+---------+
        |                   |
    DMA_ADDR             DMA_LEN
        |                   |
        +---------+---------+
                  |
             DMA_CTRL
                  |
                  v
             DMA transfer
                  |
                  v
              System RAM
                  |
                  v
             DMA_STATUS
                  |
                  v
              Interrupt
```

## **12.2 Driver structure**

Our driver needs:

```c
struct my_dma_device {
    struct device *dev;

    void __iomem *regs;
    int irq;

    void *cpu_addr;
    dma_addr_t dma_addr;

    size_t buffer_size;
};
```

Notice the two buffer addresses:

```c
void *cpu_addr;
dma_addr_t dma_addr;
```

The CPU uses `cpu_addr`.

The DMA engine uses `dma_addr`.

## **12.3 DMA allocation**

Inside the probe function:

```c
mydev->buffer_size = PAGE_SIZE;

mydev->cpu_addr =
    dma_alloc_coherent(mydev->dev,
                       mydev->buffer_size,
                       &mydev->dma_addr,
                       GFP_KERNEL);

if (!mydev->cpu_addr)
    return -ENOMEM;
```

Now we have a DMA buffer.

For an educational transmit example, we can prepare the data:

```c
memset(mydev->cpu_addr, 0xAB, mydev->buffer_size);
```

## **12.4 Program the hardware**

The driver programs the DMA address:

```c
writel(lower_32_bits(mydev->dma_addr),
       mydev->regs + DMA_ADDR);

writel(mydev->buffer_size,
       mydev->regs + DMA_LEN);
```

This assumes the hardware has a 32-bit DMA address register and the DMA mask was configured accordingly.

For a 64-bit DMA register, the driver must program both halves according to the hardware specification.

Then start the transfer:

```c
writel(DMA_START,
       mydev->regs + DMA_CTRL);
```

The device now knows where the buffer is from its DMA perspective.

## **12.5 Interrupt handling**

When the device finishes the transfer, it raises an interrupt.

A simplified interrupt handler:

```c
static irqreturn_t my_dma_irq(int irq, void *data)
{
    struct my_dma_device *mydev = data;
    u32 status;

    status = readl(mydev->regs + DMA_STATUS);

    if (!(status & DMA_DONE))
        return IRQ_NONE;

    /* Acknowledge completion using the device's defined mechanism. */
    writel(DMA_DONE, mydev->regs + DMA_STATUS);

    /*
     * Wake up a waiting process or schedule deferred processing.
     * Do not perform lengthy work in a hard IRQ handler.
     */

    return IRQ_HANDLED;
}
```

The exact status acknowledgement depends on the hardware. Some registers use write-one-to-clear semantics, others use different mechanisms.

## **12.6 Free the DMA buffer**

When the driver is shutting down:

```c
dma_free_coherent(mydev->dev,
                  mydev->buffer_size,
                  mydev->cpu_addr,
                  mydev->dma_addr);
```

The driver must first stop the DMA engine and ensure that no outstanding transfer can still access the buffer.

Do not free a DMA buffer while the device may still be accessing it.

## **12.7 Important: this is not a complete hardware driver**

A production implementation also needs:

- Resource acquisition and error handling.
- DMA mask configuration.
- Correct interrupt registration.
- Device-specific reset and initialization.
- Transfer timeout handling.
- Hardware error handling.
- DMA completion synchronization.
- Proper device removal and shutdown.
- Concurrency protection.
- Descriptor ownership and memory ordering where applicable.

The example teaches the fundamental DMA API relationship, rather than representing a complete driver for a particular controller.

# **13. DMA controller versus DMAengine framework**

There is another important distinction for Linux BSP engineers.

You may encounter two different types of DMA programming.

## **13.1 Device-integrated DMA**

Some hardware peripherals contain their own DMA engine.

Examples include:

- USB host controllers.
- Ethernet controllers.
- Storage controllers.
- Camera interfaces.

Their device-specific drivers program the controller's DMA descriptors and registers.

For example, an xHCI driver manages the USB host controller's transfer rings.

## **13.2 Generic DMA controller using DMAengine**

Other peripherals rely on a separate DMA controller.

Linux provides the DMAengine framework to manage these DMA channels.

The architecture looks like this:

```plaintext
Peripheral driver
       |
       | DMAengine client API
       v
DMAengine framework
       |
       v
DMA controller driver
       |
       v
DMA hardware
       |
       v
System RAM
```

A client driver can request a DMA channel:

```c
struct dma_chan *chan;

chan = dma_request_chan(dev, "rx");
if (IS_ERR(chan))
    return PTR_ERR(chan);
```

It can then prepare and submit a DMA transaction using the DMAengine APIs.

For example, a typical flow uses:

```c
dmaengine_prep_slave_single()
dmaengine_submit()
dma_async_issue_pending()
```

The exact parameters depend on the peripheral's transfer direction, bus addresses, width and burst configuration.

### **13.3 Important difference**

| Device-integrated DMA                                        | DMAengine                                      |
| ------------------------------------------------------------ | ---------------------------------------------- |
| DMA engine is part of the peripheral                         | Separate DMA controller is used                |
| Device driver programs device-specific descriptors/registers | Client uses DMAengine API                      |
| Example: xHCI transfer rings                                 | Example: SPI/I2S using a system DMA controller |
| Controller driver is often part of the peripheral driver     | DMA controller has its own provider driver     |

Do not confuse the DMA API with DMAengine.

The DMA API manages memory mappings and addresses.

DMAengine manages DMA transactions on controllers that use the generic DMAengine framework.

A DMAengine client may use both frameworks: DMAengine to submit the transfer, and the DMA API to manage memory where appropriate.

# **14. Device Tree and DMA configuration**

As a BSP engineer, you will also need to understand how DMA information is described in Device Tree.

A simplified example:

```dts
usb_controller: usb@... {
    compatible = "vendor,usb-controller";
    reg = <...>;
    interrupts = <...>;

    iommus = <&smmu 0x123>;
    dma-coherent;
};
```

This is illustrative only. Real bindings define the exact properties and format.

Important properties:

| Property        | Meaning                                                                    |
| --------------- | -------------------------------------------------------------------------- |
| `iommus`        | Describes the IOMMU relationship                                           |
| `dma-coherent`  | Indicates hardware DMA coherency where supported                           |
| `dma-ranges`    | Describes DMA address translation ranges in relevant bus contexts          |
| `memory-region` | Can associate a device with a reserved memory region, depending on binding |

### **14.1 What does&#x20;**`dma-coherent`**&#x20;mean?**

It describes whether the device's DMA accesses are hardware coherent with the CPU's caches, according to the platform's Device Tree and DMA implementation.

It does not mean:

- The device can access every RAM address.
- The driver can ignore DMA mapping.
- The device can update shared data structures without ordering.
- The driver can skip synchronization for every kind of DMA buffer.

You must still use the correct DMA APIs.

### **14.2 Where to investigate in a BSP?**

When debugging a DMA issue, inspect:

```plaintext
arch/arm64/boot/dts/
drivers/iommu/
drivers/dma/
drivers/base/
kernel/dma/
```

Also inspect the SoC vendor's device-tree binding documentation and the controller driver's probe function.

# **15. Debugging DMA problems**

Now let's look at common problems that appear in real BSP development.

## **15.1 DMA mapping errors**

For streaming DMA:

```c
dma_addr = dma_map_single(dev,
                          buffer,
                          size,
                          DMA_TO_DEVICE);

if (dma_mapping_error(dev, dma_addr)) {
    dev_err(dev, "DMA mapping failed\n");
    return -EIO;
}
```

Always check for mapping failure.

## **15.2 DMA address truncation**

Suppose the DMA API returns:

```plaintext
0x0000000181234000
```

But the driver writes only the lower 32 bits into a 32-bit register.

The hardware receives:

```plaintext
0x81234000
```

That may point to a completely different location.

The driver must configure a compatible DMA mask and follow the hardware's DMA address width.

## **15.3 Cache coherency problems**

Symptoms can include:

- Device receives old data.
- CPU reads stale data after DMA completion.
- Transfers work on one board but fail on another.
- Problems appear only when caches are enabled.

Investigate:

- DMA direction.
- Correct mapping API.
- Missing synchronization.
- Incorrect Device Tree coherency description.
- Incorrect ownership transitions.

## **15.4 IOMMU faults**

If the device accesses an unmapped IOVA, the SMMU can report a translation or permission fault.

Possible causes:

- Invalid DMA address programmed into hardware.
- DMA buffer unmapped too early.
- Wrong DMA mask.
- Descriptor corruption.
- Incorrect IOMMU configuration.
- Device accesses memory outside its mapped region.

Look for IOMMU fault messages in the kernel log:

```bash
dmesg | grep -i -E "iommu|smmu|translation fault|context fault"
```

## **15.5 Useful debugging commands**

```bash
dmesg | grep -i dma
dmesg | grep -i iommu
dmesg | grep -i smmu
cat /proc/iomem
```

Depending on the kernel configuration, DMA debugging may also be available through:

```plaintext
/sys/kernel/debug/dma-api/
```

Debugfs must be enabled and mounted.

Some useful kernel configuration options include:

```plaintext
CONFIG_DMA_API_DEBUG
CONFIG_IOMMU_SUPPORT
CONFIG_ARM_SMMU
CONFIG_DMADEVICES
CONFIG_DMA_ENGINE
```

The exact option names and availability depend on the kernel version and SoC.

# **16. Common DMA mistakes**

These are worth remembering.

| Mistake                                                          | Why it is wrong                                        |
| ---------------------------------------------------------------- | ------------------------------------------------------ |
| Passing a CPU pointer to hardware                                | Device needs a DMA address                             |
| Using a physical address as a DMA address                        | IOMMU or bus translation may make them different       |
| Using `kfree()` for coherent DMA memory                          | Must use `dma_free_coherent()`                         |
| Using `DMA_TO_DEVICE` for a receive buffer                       | Direction is incorrect                                 |
| Forgetting `dma_unmap_single()`                                  | Mapping resources and ownership may be left unresolved |
| Ignoring mapping errors                                          | Device may receive an invalid DMA address              |
| Freeing a buffer while DMA is active                             | Device may access freed or reused memory               |
| Assuming all ARM64 devices are coherent                          | Coherency depends on platform/device configuration     |
| Programming only half of a DMA address                           | Can make hardware access the wrong memory              |
| Using the original SG count after mapping to program descriptors | Mapped segment count may differ                        |

## **16.1 A rule worth memorizing**

```plaintext
CPU pointer:
    Used by CPU software.

DMA address:
    Used by hardware.

DMA API:
    Establishes the correct relationship.
```

This rule prevents a large class of DMA bugs.

# **17. Coherent DMA versus streaming DMA — final comparison**

Let's put the two main DMA models side by side.

| Feature                         | Coherent DMA                    | Streaming DMA                               |
| ------------------------------- | ------------------------------- | ------------------------------------------- |
| Main APIs                       | `dma_alloc_coherent()`          | `dma_map_single()`                          |
| Typical purpose                 | Descriptors, control structures | Data buffers                                |
| CPU address returned            | Yes                             | CPU pointer already exists                  |
| DMA address returned            | Yes                             | Yes                                         |
| Cache ownership synchronization | Normally not required           | Required according to mapping and ownership |
| Mapping lifetime                | Usually allocation lifetime     | Can be per-transfer or persistent           |
| Release                         | `dma_free_coherent()`           | `dma_unmap_single()`                        |
| Example                         | USB transfer descriptor ring    | USB receive payload buffer                  |

One important clarification: coherent and streaming DMA are not simply two ways of allocating memory. They describe different DMA usage and synchronization models.

# **18. Linux DMA source-code map**

When you start reading your ARM64 BSP kernel source, these are the important locations.

| Source file / directory       | What to study                      |
| ----------------------------- | ---------------------------------- |
| `include/linux/dma-mapping.h` | DMA API declarations               |
| `kernel/dma/mapping.c`        | DMA mapping implementation         |
| `kernel/dma/direct.c`         | Direct DMA mapping implementation  |
| `kernel/dma/`                 | Generic DMA mapping infrastructure |
| `drivers/iommu/`              | IOMMU subsystem                    |
| `drivers/iommu/arm/arm-smmu/` | ARM SMMU drivers                   |
| `drivers/dma/`                | DMA controller drivers             |
| `drivers/dma-buf/`            | DMA-BUF framework                  |
| `include/linux/dmaengine.h`   | DMAengine API                      |
| `drivers/usb/host/`           | USB host controller drivers        |
| `arch/arm64/`                 | ARM64 architecture support         |

Useful source searches:

```bash
grep -R "dma_alloc_coherent" drivers/
grep -R "dma_map_single" drivers/
grep -R "dma_unmap_single" drivers/
grep -R "dma_map_sg" drivers/
grep -R "dma_sync_single_for_cpu" drivers/
grep -R "dma_mmap_coherent" drivers/
grep -R "dma_request_chan" drivers/
```

For your USB learning, a particularly useful exercise is to trace how the xHCI driver prepares transfer buffers and descriptors, obtains DMA addresses, and processes transfer-completion events.

# **19. Knowledge check — Chapter 11**

**Test your understanding**

0/8 answered

**1. What does DMA allow a device to do?**

Execute kernel code

Transfer data to or from memory without CPU copying every byte

Translate CPU virtual addresses

Allocate kernel objects

**2. Which address should the device use for a DMA transfer?**

CPU virtual address

Kernel pointer

DMA address returned by the DMA API

Userspace pointer

**3. Which API allocates coherent DMA memory?**

kmalloc()

dma_alloc_coherent()

vmalloc()

alloc_pages()

**4. A device receives data from a peripheral and writes it into RAM. Which direction is appropriate?**

DMA_TO_DEVICE

DMA_FROM_DEVICE

DMA_NONE

DMA_BIDIRECTIONAL always

**5. What does an IOMMU translate?**

CPU virtual address to CPU physical address

IOVA to physical address

Kernel pointer to userspace pointer

File offset to virtual address

**6. Which API maps a scatterlist for DMA?**

dma_map_sg()

dma_alloc_coherent()

vm_insert_page()

mprotect()

**7. Does coherent DMA mean simultaneous CPU/device writes need no synchronization?**

Yes

No

**8. What is DMAengine primarily used for?**

Mapping all CPU virtual addresses

Managing transfers through generic DMA controller channels

Replacing the IOMMU

Allocating process page tables

Check answers

# **20. Connect Chapters 06–11**

You have now reached an important milestone in understanding Linux memory management.

**Your Linux memory-management learning path**

1. **Chapter 06 — Physical page allocation**

   Buddy allocator provides physical pages.
2. **Chapter 07 — Kernel memory allocation**

   `kmalloc()`, `kzalloc()` and `vmalloc()` allocate kernel memory.
3. **Chapter 08 — Virtual memory and page tables**

   Linux manages virtual address spaces and page-table translations.
4. **Chapter 09 — Page fault handling**

   Linux resolves valid memory-access faults.
5. **Chapter 10 — Memory mapping**

   `mmap()` allows memory to be mapped into userspace.
6. **Chapter 11 — DMA**

   Devices access memory through DMA mappings and device-visible addresses.

## **What should come next?**

Chapter 11 completed

# **Chapter 12 — DMA-BUF and Shared Memory: Buffer Sharing Across Linux Drivers**

This follows naturally from DMA and memory mapping.

We will study:

1. Why DMA-BUF exists.
2. What is a DMA-BUF exporter and importer?
3. `dma_buf`, `dma_buf_attachment` and `sg_table`.
4. Buffer sharing between camera, GPU and display.
5. `dma_buf_attach()` and `dma_buf_map_attachment()`.
6. Fences and synchronization.
7. Buffer mapping into userspace.
8. Android graphics buffers and the DMA-BUF ecosystem.
9. Practical driver integration.

**The big picture:** DMA explains how a device accesses memory. DMA-BUF explains how multiple devices and drivers can share that memory efficiently. Together, these concepts are essential for understanding camera, display, GPU, video and multimedia pipelines in an ARM64 Android BSP.
