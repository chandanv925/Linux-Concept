# **Chapter 12 — DMA-BUF and Shared Memory: Buffer Sharing Across Linux Drivers**

**Is this the final chapter? No.** Chapter 12 is not the end of Linux kernel memory management. It is the next major topic in our roadmap, and there are still several important areas to learn after it.

I'll first explain DMA-BUF, then give you the remaining roadmap so you can see where you're heading.

## **1. Why do we need DMA-BUF?**

In Chapter 11, we learned how a device can use DMA to transfer data directly to or from RAM.

Now consider a real Android device:

- Camera captures a frame and writes it into RAM.
- GPU needs to process that frame.
- Display controller needs to scan out the processed frame.
- Video encoder may also need access to the same frame.

The question is:

**Should the camera, GPU, display and encoder each allocate their own buffer and copy the frame between them?**

That would waste memory bandwidth, CPU time and power.

Linux provides the **DMA-BUF framework** to allow different drivers and devices to share a buffer.

[SurfaceTexture  |  Android Open Source Project](https://images.openai.com/static-rsc-4/wtyLuUDJrHBMUNM1h5WCwIMTeVgxh_uhphsj2VfqBRaZqxz9oiyQNJbnCadXmvbEgLJB8PkuANn8Mk9WKuyV4SjQzz5BCUvpeAd6YGOk8iR01H2qISZvmFbac2dep1ogdVnBb-iW5I_eq_BYHGOY_tKp0qqjrdCq_CNKAuBVOOY?purpose=inline)

[source.android.com](https://source.android.com/docs/core/graphics/arch-st?hl=zh-tw\&utm_source=chatgpt.com)

## **2. What is DMA-BUF?**

DMA-BUF is a Linux kernel framework for sharing buffers between devices and drivers.

It allows:

- One driver to allocate or export a buffer.
- Another driver to import and access that buffer.
- Multiple devices to share the same underlying memory.
- Synchronization to coordinate when a device can safely access the buffer.

The central object is:

```c
struct dma_buf;
```

Think of it as a kernel-managed representation of a shareable memory buffer.

**Important:** DMA-BUF does not itself perform the data transfer. It provides the buffer-sharing and synchronization infrastructure. Devices still use their DMA capabilities and DMA mappings to access the memory.

## **3. The exporter and importer model**

DMA-BUF has two important roles.

**Exporter driver**

Creates or owns the underlying buffer and exports it as a DMA-BUF object.

**DMA-BUF sharing**

**Importer driver**

Attaches to the shared buffer and maps it for its own device.

For example:

| Role             | Example                             |
| ---------------- | ----------------------------------- |
| Exporter         | Camera driver or graphics allocator |
| Importer         | GPU driver                          |
| Another importer | Display driver                      |
| Shared object    | `struct dma_buf`                    |

The exporter owns the buffer's backing storage and provides operations for accessing it. Importers do not independently own or free that backing storage.

## **4. Main DMA-BUF objects**

Let's understand the important structures before looking at code.

| Structure                   | Purpose                                            |
| --------------------------- | -------------------------------------------------- |
| `struct dma_buf`            | Represents the shared buffer                       |
| `struct dma_buf_ops`        | Exporter's operations for the buffer               |
| `struct dma_buf_attachment` | Represents a device attached to the buffer         |
| `struct sg_table`           | Describes memory as scatter-gather segments        |
| `struct dma_fence`          | Represents completion of asynchronous work         |
| `struct dma_resv`           | Tracks reservation and synchronization information |

These structures connect DMA-BUF to the DMA and scatter-gather concepts from Chapter 11.

## **5. How does DMA-BUF work internally?**

Let's trace a camera-to-GPU example.

**Camera driver — Exporter**

Allocates a frame buffer and exports it.

DMA-BUF file descriptor

**Userspace — Android framework**

Passes the buffer handle to another component.

Buffer handle / FD

**GPU driver — Importer**

Attaches and maps the buffer for GPU DMA.

**GPU processes the frame**

Uses its device-visible DMA addresses.

The important point is that the camera and GPU can work with the same underlying buffer rather than requiring a full copy between separate buffers.

The buffer may have different DMA addresses for different devices. An IOMMU can map the same backing pages into different device address spaces.

## **6. Step-by-step: Exporter side**

The exporter creates the backing memory and makes it shareable.

The typical API is:

```c
struct dma_buf_export_info exp_info = {
    .exp_name = "my-camera-buffer",
    .owner = THIS_MODULE,
    .ops = &my_dma_buf_ops,
    .size = buffer_size,
    .flags = O_RDWR,
    .priv = my_buffer,
};

struct dma_buf *dmabuf;

dmabuf = dma_buf_export(&exp_info);

if (IS_ERR(dmabuf))
    return PTR_ERR(dmabuf);
```

Here:

- `exp_name`: identifies the exporter.
- `owner`: module ownership.
- `ops`: callbacks implemented by the exporter.
- `size`: buffer size.
- `priv`: exporter-specific private data.

The exporter must provide suitable callbacks through `struct dma_buf_ops`. For example:

```c
static const struct dma_buf_ops my_dma_buf_ops = {
    .attach = my_attach,
    .detach = my_detach,
    .map_dma_buf = my_map_dma_buf,
    .unmap_dma_buf = my_unmap_dma_buf,
    .release = my_release,
    .mmap = my_mmap,
    .vmap = my_vmap,
    .vunmap = my_vunmap,
};
```

This is an illustrative subset. The exact callbacks required depend on the exporter and kernel version.

### **What happens after export?**

A DMA-BUF can be exposed to userspace as a file descriptor:

```c
int fd;

fd = dma_buf_fd(dmabuf, O_CLOEXEC);

if (fd < 0)
    return fd;
```

This FD can be passed to another process using mechanisms such as Unix-domain socket FD passing.

**Important distinction:** The FD is a handle to the shared buffer, not the physical address of the buffer.

## **7. Step-by-step: Importer side**

Suppose the GPU driver receives the DMA-BUF FD.

### **Step 1 — Get the DMA-BUF object**

```c
struct dma_buf *dmabuf;

dmabuf = dma_buf_get(fd);

if (IS_ERR(dmabuf))
    return PTR_ERR(dmabuf);
```

The importer now has a kernel reference to the shared buffer.

### **Step 2 — Attach the device**

```c
struct dma_buf_attachment *attachment;

attachment = dma_buf_attach(dmabuf, gpu_dev);

if (IS_ERR(attachment)) {
    dma_buf_put(dmabuf);
    return PTR_ERR(attachment);
}
```

This tells the DMA-BUF framework that the GPU device wants to access the buffer.

### **Step 3 — Map the buffer for DMA**

```c
struct sg_table *sgt;

sgt = dma_buf_map_attachment(
    attachment,
    DMA_TO_DEVICE
);

if (IS_ERR(sgt)) {
    dma_buf_detach(dmabuf, attachment);
    dma_buf_put(dmabuf);
    return PTR_ERR(sgt);
}
```

The importer receives an `sg_table` describing the mapped DMA segments.

For a GPU reading the camera frame, `DMA_TO_DEVICE` is appropriate because the data travels from memory to the GPU.

### **Step 4 — Program the device**

The importer uses the mapped DMA segments according to its hardware requirements.

For example, a device might use:

```c
struct scatterlist *sg;
int i;

for_each_sg(sgt->sgl, sg, sgt->nents, i) {
    dma_addr_t addr = sg_dma_address(sg);
    unsigned int len = sg_dma_len(sg);

    /* Add addr and len to the device's descriptors. */
}
```

This is illustrative: actual hardware may require a specific descriptor format, alignment and segment limits.

### **Step 5 — Unmap and release**

When the device has finished using the mapping:

```c
dma_buf_unmap_attachment(
    attachment,
    sgt,
    DMA_TO_DEVICE
);

dma_buf_detach(dmabuf, attachment);
dma_buf_put(dmabuf);
```

Do not unmap or detach while the device is still accessing the buffer.

## **8. Why do we need&#x20;**`dma_buf_attach()`**?**

You might wonder why the importer cannot simply take the DMA-BUF and start accessing it.

Because different devices have different DMA requirements.

For example:

- Camera may have a 32-bit DMA mask.
- GPU may support a wider DMA address.
- Display controller may have alignment or segment restrictions.
- Each device may use a different IOMMU domain.

The attachment establishes the relationship between a device and the shared buffer.

The mapping operation then provides the DMA-address representation suitable for that device.

[File:Generic Buffer Sharing Mechanism for Mediated Devices.pdf - KVM](https://images.openai.com/static-rsc-4/cVqGPQEGRfwg6hZWVehuk7NBUNSC_mIePXSn2YY_hTtNg2wnaAwf_ava2FswFs9d96LeeZKXIp8R9qe3CeDorKfvBfpjtdX_tzzrxHEW0ai8oDOsF4s2YxQwH3uKpgir6m7Ld6XLXt78sirpAxWKTz9Z8bWobgtCXzsX1kfa19o?purpose=inline)

[linux-kvm.org](https://www.linux-kvm.org/page/File%3AGeneric_Buffer_Sharing_Mechanism_for_Mediated_Devices.pdf?page=11\&utm_source=chatgpt.com)

## **9. CPU access to a DMA-BUF**

Sometimes the CPU also needs to read or write the shared buffer.

For example:

- CPU reads a captured image.
- CPU updates a portion of a graphics buffer.
- CPU performs image processing.

DMA-BUF provides CPU access synchronization operations:

```c
dma_buf_begin_cpu_access(dmabuf, DMA_FROM_DEVICE);

/* CPU accesses the buffer here. */

dma_buf_end_cpu_access(dmabuf, DMA_FROM_DEVICE);
```

The direction must reflect the intended data flow.

The exporter implements the relevant synchronization/cache-management behavior through its operations.

For a kernel CPU mapping, DMA-BUF also provides mapping interfaces such as `dma_buf_vmap()` and `dma_buf_vunmap()` in supported kernel versions.

**Do not confuse these operations:**

- `dma_buf_map_attachment()` — maps the buffer for a device.
- `dma_buf_vmap()` — provides a CPU virtual mapping.
- `dma_buf_mmap()` — allows an appropriate userspace mapping.

They serve different purposes.

## **10. Synchronization: DMA fences**

This is one of the most important parts of DMA-BUF.

Imagine this sequence:

1. Camera starts writing a frame.
2. GPU starts reading that frame.
3. Camera has not finished writing.
4. GPU reads incomplete image data.

The result could be a corrupted frame.

We need synchronization.

Linux uses **DMA fences** to represent the completion of asynchronous operations.

A fence can represent:

- A camera write operation.
- A GPU rendering operation.
- A display operation.
- Completion of another device's DMA operation.

The important structure is:

```c
struct dma_fence;
```

DMA-BUF reservation objects use:

```c
struct dma_resv;
```

The reservation object tracks synchronization dependencies associated with a buffer.

### **Implicit versus explicit synchronization**

| Type                     | Meaning                                                                              |
| ------------------------ | ------------------------------------------------------------------------------------ |
| Implicit synchronization | Dependencies are tracked through the buffer's reservation object                     |
| Explicit synchronization | The producer and consumer exchange synchronization objects, such as fences, directly |

For example, with implicit synchronization, the GPU driver can check the relevant dependencies before using a buffer.

With explicit synchronization, userspace or another component may pass a fence representing completion of an operation.

**Remember:** A DMA-BUF FD alone does not mean the buffer is ready to use. Sharing and synchronization are separate responsibilities.

## **11. How Android uses DMA-BUF**

This is particularly important when working on an Android Linux BSP.

Consider the camera pipeline:

[HAL 子系统  |  Android Open Source Project](https://images.openai.com/static-rsc-4/5zJpeIr_zDdBmDq5V0wHrJX69oTiixoHfCfWFEYmkl3I1DuNeHINKl8nr-1DpBl-ciwUQOJMw1Ak9UOtbQt2itA7yVIfqwZjv37HQYmHjI0gw4h2tyz7qVdvxHGGrlE3-K8j-XbyNeyKBgdICMxTLkddfqPq4Ht2ZiyCjMHALgs?purpose=inline)

[source.android.google.cn](https://source.android.google.cn/docs/core/camera/camera3_requests_hal?hl=zh-cn\&utm_source=chatgpt.com)

A simplified flow:

1. Android camera framework requests buffers.
2. The graphics allocator (commonly through the gralloc/HAL ecosystem) provides graphics buffers.
3. Camera hardware writes image data into a buffer.
4. The buffer is shared with GPU or other consumers.
5. GPU may process or compose the image.
6. Hardware Composer coordinates display composition.
7. Display controller reads the buffer and sends pixels to the panel.

DMA-BUF is an important kernel mechanism underlying many of these sharing paths.

Android graphics interfaces and implementations vary by release and vendor. Modern Android systems commonly use graphics-buffer handles and synchronization fences, while older systems may have used ION-based allocation paths. ION is not the same thing as DMA-BUF: DMA-BUF is the sharing framework, and ION was historically a buffer allocation framework.

## **12. DMA-BUF versus ordinary DMA**

Let's compare what we have learned.

| Feature                | DMA API                                    | DMA-BUF                                         |
| ---------------------- | ------------------------------------------ | ----------------------------------------------- |
| Main purpose           | Make memory accessible to a device         | Share buffers between devices/drivers           |
| Main APIs              | `dma_map_single()`, `dma_alloc_coherent()` | `dma_buf_export()`, `dma_buf_attach()`          |
| Device mapping         | Yes                                        | Yes, through attachment mapping                 |
| Sharing across drivers | Not its primary purpose                    | Yes                                             |
| Synchronization        | DMA ownership and cache synchronization    | Buffer sharing plus synchronization integration |
| Common use             | USB, Ethernet, storage DMA                 | Camera, GPU, display buffer sharing             |

They work together rather than replacing each other.

## **13. Where does DMA-BUF sit in the kernel source?**

When you explore a Linux kernel source tree, these are useful places to start:

| Source path                   | What to study                    |
| ----------------------------- | -------------------------------- |
| `include/linux/dma-buf.h`     | DMA-BUF public interfaces        |
| `drivers/dma-buf/dma-buf.c`   | Core DMA-BUF implementation      |
| `drivers/dma-buf/dma-fence.c` | Fence implementation             |
| `include/linux/dma-resv.h`    | Reservation object definitions   |
| `drivers/dma-buf/dma-resv.c`  | Reservation implementation       |
| `include/linux/scatterlist.h` | Scatter-gather structures        |
| `kernel/dma/`                 | DMA mapping implementation       |
| `drivers/gpu/drm/`            | DRM/GPU/display integration      |
| `drivers/media/`              | Media and camera-related drivers |

The precise source organization can vary by kernel version.

Useful commands:

```bash
grep -R "dma_buf_export" drivers/
grep -R "dma_buf_attach" drivers/
grep -R "dma_buf_map_attachment" drivers/
grep -R "dma_buf_mmap" drivers/
grep -R "dma_buf_begin_cpu_access" drivers/
grep -R "dma_fence" drivers/
```

## **14. Common DMA-BUF mistakes**

1. **Using a buffer before the producer has finished:** missing fence synchronization can cause corrupted data.
2. **Forgetting to unmap:** can leave DMA mappings and associated resources active.
3. **Detaching too early:** the device must stop accessing the buffer first.
4. **Treating an FD as a DMA address:** the FD is only a handle.
5. **Assuming all devices see the same DMA address:** mappings can differ between devices.
6. **Ignoring CPU cache synchronization:** CPU and device access must follow the DMA-BUF synchronization rules.
7. **Releasing references incorrectly:** balance `dma_buf_get()` with `dma_buf_put()`, and attachment/map operations with their matching cleanup operations.

## **15. Complete flow: camera to GPU to display**

Here is the overall sequence.

1. **Camera allocates a frame buffer**

   Backing memory is obtained and prepared by the exporter.
2. **Camera exports DMA-BUF**

   `dma_buf_export()` creates the shareable buffer object.
3. **Userspace passes the buffer handle**

   The FD is passed to the GPU/display pipeline.
4. **GPU attaches and maps**

   `dma_buf_attach()` and `dma_buf_map_attachment()` establish the GPU's DMA mapping.
5. **Synchronization is checked**

   Fences ensure the camera has finished writing before the GPU reads.
6. **GPU processes the frame**

   GPU hardware accesses memory through its DMA address space.
7. **Display imports the buffer**

   Display controller gets its own attachment and DMA mapping.
8. **Display scans out the frame**

   The display engine reads the image and drives the screen.

This is why DMA-BUF matters so much in Android BSP development: several hardware blocks can work on shared memory without requiring a full CPU copy at every stage.

## **16. Chapter 12 knowledge check**

Try these questions to check your understanding.

**Chapter 12 quiz**

0 / 5 answered

**1. What is the primary purpose of DMA-BUF?**

To share buffers between drivers and devices

To replace the CPU MMU

To allocate only physically contiguous memory

**2. Which structure represents a DMA-BUF object?**

struct page

struct dma_buf

struct mm_struct

**3. What does dma_buf_attach() do?**

Attaches a device to a DMA-BUF

Starts the device's DMA engine

Creates a userspace process

**4. What does dma_buf_map_attachment() return?**

A file descriptor

A page-table root

An sg_table describing the device DMA mapping

**5. What is the purpose of a DMA fence?**

To allocate memory

To represent completion and coordinate asynchronous work

To translate a CPU virtual address

Check answers

## **17. How many chapters are still pending?**

Our roadmap has reached Chapter 12. I recommend taking it through **Chapter 18** to cover the major Linux memory-management areas relevant to kernel and BSP development.

## **Linux kernel memory roadmap**

**Chapters 01–11**

Completed

Memory architecture, physical allocation, virtual memory, page faults, mmap, DMA and IOMMU.

**Chapter 12 — DMA-BUF**

Completed

Shared memory, exporter/importer, scatter-gather and fences.

**Remaining chapters**

1. **Chapter 13 — Linux Memory Reclaim**

   `kswapd`, direct reclaim, page reclaim, watermarks and memory pressure.
2. **Chapter 14 — Linux Page Cache and File-backed Memory**

   File reads, page cache, buffered I/O, writeback and dirty pages.
3. **Chapter 15 — Linux OOM Killer and Memory Pressure**

   OOM handling, allocation failures, memory limits and debugging.
4. **Chapter 16 — Huge Pages and Transparent Huge Pages**

   HugeTLB, THP, PMD mappings, TLB pressure and performance.
5. **Chapter 17 — Reserved Memory and Boot-Time Memory Management**

   Device Tree reserved-memory, memblock, CMA, carveouts and memory initialization.
6. **Chapter 18 — Linux Memory Debugging and Performance Analysis**

   KASAN, KFENCE, kmemleak, page owner, fragmentation analysis and practical debugging.

# **12**

Chapters covered

# **6**

Chapters remaining

This is our proposed learning roadmap, not a fixed official Linux curriculum.

**After Chapter 18**, we will have covered the major foundations of Linux kernel memory management. We can then move into advanced practical BSP exercises involving memory allocation, DMA, camera, GPU, display and device drivers.

My recommendation is to continue in order, because Chapters 13–18 connect the allocation and DMA concepts we've already learned to the way a real Linux system manages memory under pressure.

Next: **Chapter 13 — Linux Memory Reclaim: kswapd, Direct Reclaim and Memory Pressure.**
