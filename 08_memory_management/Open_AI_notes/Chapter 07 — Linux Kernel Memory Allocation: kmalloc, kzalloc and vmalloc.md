# **Chapter 07 — Linux Kernel Memory Allocation: kmalloc, kzalloc and vmalloc**

In this chapter, we will understand how Linux kernel code requests memory for its own use.

As a Linux kernel/BSP engineer, you will use memory allocation APIs regularly when writing:

- I2C sensor drivers.
- USB and platform drivers.
- Interrupt-handling code.
- Character device drivers.
- Device initialization and probe functions.
- DMA-capable hardware drivers.

You have already learned about physical pages and the buddy allocator in Chapter 06. Now we will move one level higher and understand how Linux provides convenient memory allocation interfaces to kernel developers.

By the end, you should be able to explain:

1. What happens internally when `kmalloc()` is called.
2. What `kzalloc()` does differently.
3. How `vmalloc()` works.
4. Why `kmalloc()` provides physical contiguity but `vmalloc()` generally does not.
5. How SLUB works.
6. Which allocation API to use in a device driver.
7. How GFP flags affect allocation.
8. How to identify and avoid common memory allocation bugs.

## **1. First understand why we need different allocation APIs**

Imagine you are writing an I2C temperature sensor driver.

Your driver needs to maintain information about the sensor:

```c
struct temperature_sensor {
    struct i2c_client *client;

    int temperature;
    int calibration_value;

    bool enabled;
};
```

You need memory to store this structure.

You could request memory using:

```c
struct temperature_sensor *sensor;

sensor = kmalloc(sizeof(*sensor), GFP_KERNEL);
```

But suppose you are writing a video driver that needs a large 10 MB buffer.

Would you use `kmalloc()`?

Possibly not. A large physically contiguous allocation can be difficult to satisfy because of memory fragmentation.

Linux provides different memory allocation APIs because different situations have different requirements.

| API                    | Main purpose                                                                        |
| ---------------------- | ----------------------------------------------------------------------------------- |
| `kmalloc()`            | Allocate small or medium kernel objects                                             |
| `kzalloc()`            | Allocate kernel memory and zero-initialize it                                       |
| `vmalloc()`            | Allocate virtually contiguous memory backed by potentially scattered physical pages |
| `alloc_pages()`        | Allocate physical page blocks                                                       |
| `dma_alloc_coherent()` | Allocate memory suitable for coherent DMA                                           |

The key is to understand what each API guarantees.

## **2. What is kmalloc()?**

`kmalloc()` is one of the most frequently used kernel memory allocation APIs.

It allocates a block of memory that is:

- Contiguous in kernel virtual address space.
- Contiguous in physical memory.
- Suitable for normal kernel object allocation.
- Not automatically initialized to zero.

Example:

```c
void *ptr;

ptr = kmalloc(1024, GFP_KERNEL);

if (!ptr)
    return -ENOMEM;
```

This requests 1024 bytes of memory.

If successful, Linux returns a kernel virtual address.

### **2.1 What does physically contiguous mean?**

Suppose you request 8 KB:

```c
ptr = kmalloc(8192, GFP_KERNEL);
```

With 4 KB pages, the allocated region must be backed by two physically adjacent pages.

Conceptually:

**kmalloc() allocation**

Kernel virtual address space

**Page A**

4 KB

**Page B**

4 KB

Physical memory backing

**PFN 100**

**PFN 101**

Physically contiguous

The virtual addresses are contiguous, and the underlying physical pages are contiguous too.

This physical contiguity is one of the important differences between `kmalloc()` and `vmalloc()`.

### **2.2 What happens internally when you call kmalloc()?**

Let's look at the broad internal architecture.

## **kmalloc allocation path**

**Device driver**

`kmalloc(1024, GFP_KERNEL)`

**Kernel allocation API**

`kmalloc()`

**SLUB allocator**

Finds a suitable object size class.

**SLUB slab**

Allocates an available object from a slab.

**Buddy allocator**

Supplies physical pages when the slab needs backing memory.

This is a simplified architecture, not an exact call trace for every allocation. Large allocations and special allocation paths may bypass the ordinary small-object slab path.

The important relationship is:

```plaintext
kmalloc()
   |
   v
SLUB
   |
   v
Buddy allocator
   |
   v
Physical pages
```

The buddy allocator provides physical pages. SLUB divides those pages into smaller objects that kernel code can allocate efficiently.

## **3. What is SLUB?**

SLUB is the default slab allocator in many Linux kernel configurations. It is responsible for efficiently allocating and freeing small kernel objects.

You can think of it as a layer that takes larger physical memory pages and divides them into smaller allocation units.

### **3.1 Why do we need SLUB?**

Imagine your driver repeatedly allocates this structure:

```c
struct sensor_data {
    int temperature;
    int humidity;
    bool active;
};
```

Suppose the structure occupies 12 bytes.

It would be inefficient to allocate an entire 4 KB physical page every time you need one 12-byte structure.

Instead, SLUB obtains pages and divides them into many objects.

[Linux SLUB Allocator Internals and Debugging, Part 1 of 4 | linux](https://images.openai.com/static-rsc-4/fv752C_rcnfsCfm3mFKk5XL62UX_mX0wjBXIEke5DZlVG5fFEoFanWs0Vagd4Kv7stbVTFrgyyshVOO7LYUExxRMke3kXwEwF8ylTzR0txVnpI-0rtaaH8g7l55iKqmQZO-kovm-il2pzO_nDjqThu-V0z9r-KHGEP7SqOMGgi8?purpose=inline)

[blogs.oracle.com](https://blogs.oracle.com/linux/linux-slub-allocator-internals-and-debugging-1?utm_source=chatgpt.com)

Conceptually:

```plaintext
Buddy allocator gives SLUB a page
              |
              v
       4 KB physical page
              |
              v
     SLUB divides it into objects
              |
      +-------+-------+-------+
      |       |       |       |
      v       v       v       v
    Obj 1   Obj 2   Obj 3   Obj 4
```

When your driver calls `kmalloc()`, SLUB can return an available object from a suitable cache.

### **3.2 What is a slab cache?**

A cache contains objects of a particular allocation size or type.

For example, Linux has general-purpose kmalloc size classes. The exact sizes and layout depend on architecture and kernel configuration.

A simplified example:

| Requested size | Possible cache size |
| -------------- | ------------------- |
| 8 bytes        | 8-byte class        |
| 20 bytes       | 32-byte class       |
| 60 bytes       | 64-byte class       |
| 100 bytes      | 128-byte class      |
| 500 bytes      | 512-byte class      |
| 1000 bytes     | 1024-byte class     |

Suppose you request:

```c
ptr = kmalloc(100, GFP_KERNEL);
```

SLUB may satisfy this request from a 128-byte size class.

That means the object can occupy more space than the requested 100 bytes.

This is one source of internal memory waste.

### **3.3 What happens when a cache becomes empty?**

Suppose a particular SLUB cache has no free objects.

SLUB needs additional backing memory.

The broad flow is:

```plaintext
kmalloc(100)
     |
     v
SLUB checks suitable cache
     |
     v
No free object available
     |
     v
Request backing page(s)
     |
     v
Buddy allocator
     |
     v
Physical page(s) supplied
     |
     v
SLUB divides page into objects
     |
     v
Return object to caller
```

So now you can understand why Chapter 06 and Chapter 07 are connected.

The buddy allocator manages physical pages, while SLUB manages smaller objects inside those pages.

### **3.4 Where is SLUB implemented?**

Study:

```plaintext
mm/slub.c
mm/slab_common.c
include/linux/slab.h
```

Useful commands:

```bash
grep -n "kmalloc" include/linux/slab.h
grep -n "kmalloc" mm/slub.c
grep -n "slab_alloc" mm/slub.c
grep -n "kmem_cache_alloc" mm/slub.c
```

A useful additional command on a running system is:

```bash
cat /proc/slabinfo
```

It shows information about slab caches, including object counts and cache sizes.

## **4. What is kzalloc()?**

`kzalloc()` is very similar to `kmalloc()`, but it initializes the allocated memory to zero.

Example:

```c
struct sensor_data *data;

data = kzalloc(sizeof(*data), GFP_KERNEL);

if (!data)
    return -ENOMEM;
```

After successful allocation, the structure's memory is zeroed.

Conceptually:

```plaintext
kmalloc():

Allocated memory:
+-------------------------+
| old or unspecified data |
+-------------------------+

kzalloc():

Allocated memory:
+-------------------------+
| 0 | 0 | 0 | 0 | 0 | 0  |
+-------------------------+
```

### **4.1 Why is zero initialization useful?**

Imagine this structure:

```c
struct my_device {
    int temperature;
    int error_count;
    bool enabled;
    void *buffer;
};
```

If you use `kmalloc()`:

```c
dev = kmalloc(sizeof(*dev), GFP_KERNEL);
```

The fields contain uninitialized values until you explicitly initialize them.

For example, `enabled` could contain a nonzero value. `buffer` could contain an invalid pointer value.

If you use `kzalloc()`:

```c
dev = kzalloc(sizeof(*dev), GFP_KERNEL);
```

The allocated bytes are initially zero.

So:

```plaintext
temperature = 0
error_count = 0
enabled = false
buffer = NULL
```

This is convenient and often safer for device structures.

However, zeroing memory does not replace proper initialization. You must still initialize locks, lists, work items, completions, and other kernel objects using their appropriate initialization functions.

### **4.2 Is kzalloc() a separate allocator?**

No. It is a convenience interface built on the kernel's normal allocation infrastructure.

Conceptually:

```c
kzalloc(size, flags);
```

means:

```c
kmalloc(size, flags);
memset(memory, 0, size);
```

The actual implementation may use optimized zeroing paths rather than literally performing these two operations in this exact form.

### **4.3 When should you use kmalloc() versus kzalloc()?**

| Situation                                                             | Suitable choice   |
| --------------------------------------------------------------------- | ----------------- |
| You will initialize every byte yourself                               | `kmalloc()`       |
| You need zero-initialized memory                                      | `kzalloc()`       |
| You allocate a device structure with many fields                      | Often `kzalloc()` |
| You allocate a buffer that will immediately be completely overwritten | Often `kmalloc()` |
| You need an array with overflow-safe size calculation                 | `kcalloc()`       |

Remember that uninitialized kernel memory must never be copied to userspace or exposed to hardware in a way that leaks old contents.

## **5. What is vmalloc()?**

Now let's understand the third important allocation API.

`vmalloc()` allocates memory that is:

- Contiguous in kernel virtual address space.
- Not necessarily contiguous in physical memory.
- Mapped into the kernel virtual address space through page tables.

Example:

```c
void *buffer;

buffer = vmalloc(1024 * 1024);

if (!buffer)
    return -ENOMEM;
```

This requests 1 MB of virtually contiguous kernel memory.

### **5.1 Why do we need vmalloc()?**

Imagine your system has enough free physical memory for a 1 MB allocation, but the free physical pages are scattered.

For example:

```plaintext
Physical memory:

Page 1:  allocated
Page 2:  free
Page 3:  allocated
Page 4:  free
Page 5:  allocated
Page 6:  free
Page 7:  allocated
Page 8:  free
...
```

The buddy allocator may not be able to provide a large physically contiguous block.

But the kernel can allocate individual physical pages and map them next to each other in virtual address space.

That is what `vmalloc()` makes possible.

### **5.2 How does vmalloc() work?**

Let's say you request 16 KB:

```c
buffer = vmalloc(16 * 1024);
```

Assume a 4 KB page size.

Linux needs four physical pages.

They might be located at:

```plaintext
Physical memory:

Page A: PFN 100
Page B: PFN 250
Page C: PFN 900
Page D: PFN 1200
```

These physical pages are not adjacent.

Linux establishes virtual mappings so they appear as a contiguous range to the kernel.

**vmalloc() memory mapping**

**Kernel virtual address space**

**VA 0**

4 KB

**VA 1**

4 KB

**VA 2**

4 KB

**VA 3**

4 KB

Four adjacent virtual pages

Page table mappings

**Physical memory**

**PFN 100**

4 KB

**PFN 250**

4 KB

**PFN 900**

4 KB

**PFN 1200**

4 KB

Physical pages can be scattered throughout RAM.

The kernel page tables make the virtual range contiguous even though the physical backing pages are scattered.

This is the key concept:

`vmalloc()`**&#x20;gives you virtual contiguity, not guaranteed physical contiguity.**

### **5.3 What happens internally?**

A simplified flow:

```plaintext
Driver
  |
  v
vmalloc(size)
  |
  v
Reserve virtual address range
  |
  v
Allocate physical pages
  |
  v
Create kernel page-table mappings
  |
  v
Return contiguous virtual address
```

The exact implementation involves the vmalloc subsystem, page allocation, mapping and bookkeeping operations.

Important source files:

```plaintext
mm/vmalloc.c
include/linux/vmalloc.h
```

Useful searches:

```bash
grep -n "vmalloc" mm/vmalloc.c
grep -n "vfree" mm/vmalloc.c
grep -n "vmalloc" include/linux/vmalloc.h
```

### **5.4 How do you free vmalloc memory?**

Use:

```c
vfree(buffer);
```

Do not use:

```c
kfree(buffer);
```

Similarly, memory allocated with `kmalloc()` or `kzalloc()` should be released with:

```c
kfree(ptr);
```

The freeing function must match the allocation API.

## **6. kmalloc() versus kzalloc() versus vmalloc()**

This is the most important comparison in this chapter.

| Feature                   | `kmalloc()`                                                | `kzalloc()`                   | `vmalloc()`                       |
| ------------------------- | ---------------------------------------------------------- | ----------------------------- | --------------------------------- |
| Kernel virtual contiguity | Yes                                                        | Yes                           | Yes                               |
| Physical contiguity       | Yes                                                        | Yes                           | Not guaranteed                    |
| Zero initialized          | No                                                         | Yes                           | No                                |
| Main use                  | Kernel objects and buffers                                 | Zeroed kernel objects         | Larger virtual buffers            |
| Allocation mechanism      | Usually SLUB; larger requests may use page allocator paths | Same as kmalloc, with zeroing | vmalloc subsystem                 |
| Free API                  | `kfree()`                                                  | `kfree()`                     | `vfree()`                         |
| Can sleep?                | Depends on GFP flags                                       | Depends on GFP flags          | Yes, normal `vmalloc()` can sleep |

### **6.1 Which one should you choose?**

**A simple selection guide**

**Do you need physically contiguous memory?**

Yes → consider `kmalloc()` or page allocation, subject to size and constraints.

No → continue below.

**Do you need a large virtually contiguous buffer?**

Yes → consider `vmalloc()`.

**Do you need a small or medium kernel object?**

Use `kmalloc()` if you initialize it yourself, or `kzalloc()` if zero initialization is useful.

A practical rule:

- Device configuration structure: usually `kzalloc()`.
- Small temporary kernel buffer: often `kmalloc()`.
- Large CPU-only buffer: consider `vmalloc()`.
- Device DMA buffer: use the DMA API, not an ordinary allocation API chosen only for its physical layout.

## **7. Other useful kernel allocation APIs**

There are several related interfaces worth knowing.

### **7.1 kcalloc()**

Suppose you want an array of 100 structures.

You could write:

```c
items = kzalloc(100 * sizeof(*items), GFP_KERNEL);
```

But multiplication can overflow for sufficiently large values.

A safer interface is:

```c
items = kcalloc(100, sizeof(*items), GFP_KERNEL);
```

`kcalloc()` allocates an array and zero-initializes it, while checking the multiplication for overflow.

### **7.2 krealloc()**

Suppose you already have an allocation and need to change its size.

Use:

```c
new_ptr = krealloc(old_ptr, new_size, GFP_KERNEL);
```

Important: if `krealloc()` fails, the original allocation remains valid. Don't overwrite your only pointer before checking the result.

Safer pattern:

```c
void *new_ptr;

new_ptr = krealloc(old_ptr, new_size, GFP_KERNEL);

if (!new_ptr)
    return -ENOMEM;

old_ptr = new_ptr;
```

### **7.3 kvcalloc()**

For a potentially large array where virtual contiguity is acceptable, you can consider:

```c
items = kvcalloc(count, sizeof(*items), GFP_KERNEL);
```

It provides zero-initialized memory and can use a vmalloc-backed allocation when appropriate.

Free it using:

```c
kvfree(items);
```

This is useful when the array might be too large for a practical contiguous physical allocation.

### **7.4 devm_kzalloc()**

This is especially useful in device drivers.

Suppose your I2C sensor driver allocates its device structure in the `probe()` function.

You can use:

```c
sensor = devm_kzalloc(&client->dev,
                      sizeof(*sensor),
                      GFP_KERNEL);
```

The `devm_` prefix means **device-managed resource**.

When the device is detached and its managed resources are released, Linux automatically frees this allocation.

You normally do not need to call `kfree(sensor)` yourself.

Important: devres cleanup occurs when the device is detached or its probe fails. It does not mean the memory is freed whenever your function returns.

## **8. GFP flags: how allocation context affects memory allocation**

You saw `GFP_KERNEL` in the previous examples. Let's understand it more carefully.

When a driver requests memory, it must tell Linux what operations are permitted while attempting the allocation.

This matters because some kernel contexts cannot sleep.

### **8.1 GFP_KERNEL**

```c
ptr = kmalloc(1024, GFP_KERNEL);
```

This is the normal allocation mode for process context.

The allocator may enter memory reclaim and sleep if necessary.

Use it in places such as:

- Device `probe()` functions.
- Normal process-context operations.
- Workqueue functions.
- Other contexts where sleeping is allowed.

### **8.2 GFP_ATOMIC**

```c
ptr = kmalloc(128, GFP_ATOMIC);
```

This is for contexts that cannot sleep, such as certain interrupt or spinlock-held contexts.

However, it can still fail. It is not a guarantee of memory availability.

For interrupt-driven devices, a better design is often:

```plaintext
Process context:
    Allocate buffer
         |
         v
Interrupt context:
    Reuse existing buffer
         |
         v
Workqueue:
    Process data
         |
         v
Process context:
    Release buffer
```

### **8.3 GFP_NOWAIT**

```c
ptr = kmalloc(1024, GFP_NOWAIT);
```

This requests an allocation without entering direct reclaim or sleeping while waiting for memory.

It may fail even when reclaim might otherwise have made memory available.

### **8.4 Summary of common flags**

| Flag         | General behaviour                                    |
| ------------ | ---------------------------------------------------- |
| `GFP_KERNEL` | Normal sleepable kernel allocation                   |
| `GFP_ATOMIC` | Non-sleeping allocation for atomic contexts          |
| `GFP_NOWAIT` | Avoid direct reclaim and waiting                     |
| `GFP_NOIO`   | Restrict reclaim from initiating I/O                 |
| `GFP_NOFS`   | Restrict reclaim from entering filesystem operations |
| `GFP_DMA`    | Request memory from a DMA zone where supported       |

These are allocation policies, not different memory allocation functions.

### **8.5 Why must we avoid GFP_KERNEL in an interrupt handler?**

Imagine a device generates an interrupt.

Your interrupt handler executes:

```c
static irqreturn_t sensor_irq(int irq, void *data)
{
    void *buffer;

    buffer = kmalloc(1024, GFP_KERNEL);

    return IRQ_HANDLED;
}
```

This is incorrect because `GFP_KERNEL` may sleep, but a hard interrupt handler cannot sleep.

A more appropriate design is to allocate the buffer earlier, before interrupts are enabled or in the device initialization path, and reuse it in the handler.

This connects directly to your earlier interrupt-driver learning:

**Memory allocation rules depend on the execution context, not just on the size of the requested buffer.**

## **9. Physical address versus virtual address: a practical comparison**

Let's connect Chapter 03, Chapter 06 and Chapter 07.

Suppose you allocate memory using:

```c
void *ptr = kmalloc(4096, GFP_KERNEL);
```

The returned `ptr` is a kernel virtual address.

The CPU uses its MMU to translate that address to a physical address.

```plaintext
Kernel code
    |
    v
ptr (kernel virtual address)
    |
    v
ARM64 MMU
    |
    v
Physical address
    |
    v
DDR memory
```

For a normal kmalloc allocation, the backing physical memory is contiguous.

Now consider:

```c
void *ptr = vmalloc(8192);
```

The returned pointer is still a kernel virtual address, but the underlying physical pages may be scattered.

The CPU can access them because the kernel page tables contain the necessary mappings.

### **9.1 Why does this matter for drivers?**

Suppose you write a driver for a DMA-capable device.

The hardware does not generally understand the kernel's virtual address.

If you give a device this:

```c
device_register = (u32)ptr;
```

you are incorrectly assuming that a CPU virtual address is a valid device DMA address.

The device needs a DMA address obtained through the DMA API.

Even a physically contiguous `kmalloc()` allocation should not be assumed to have a device-visible address equal to its CPU physical address.

The IOMMU may translate the DMA address, and the bus may have address offsets or limits.

**Remember:**

- CPU virtual address: used by kernel CPU code.
- CPU physical address: identifies a physical memory location.
- DMA address: used by a device for DMA transactions.

They are related, but they are not interchangeable.

## **10. A realistic I2C sensor driver example**

Let's use the sensor-driver scenario you've been learning about.

Suppose you have an I2C temperature sensor.

You need a structure to store:

- The I2C client.
- Temperature readings.
- Sensor state.
- A mutex.
- A work item.

A simplified structure:

```c
struct temp_sensor {
    struct i2c_client *client;

    int temperature;
    bool enabled;

    struct mutex lock;
    struct work_struct work;
};
```

In your `probe()` function, you need to allocate it.

A good pattern is:

```c
static int temp_sensor_probe(struct i2c_client *client)
{
    struct temp_sensor *sensor;

    sensor = devm_kzalloc(&client->dev,
                          sizeof(*sensor),
                          GFP_KERNEL);

    if (!sensor)
        return -ENOMEM;

    sensor->client = client;

    mutex_init(&sensor->lock);
    INIT_WORK(&sensor->work, temp_sensor_work);

    i2c_set_clientdata(client, sensor);

    return 0;
}
```

Let's understand the allocation:

```c
sensor = devm_kzalloc(&client->dev,
                      sizeof(*sensor),
                      GFP_KERNEL);
```

- `&client->dev`: associates the managed allocation with this device.
- `sizeof(*sensor)`: requests enough space for the structure.
- `GFP_KERNEL`: normal sleepable allocation.
- `devm_kzalloc()`: zero-initializes the memory and automatically manages its lifetime.

Notice that the mutex and work item still need explicit initialization.

The driver does not need to call `kfree(sensor)` in its remove function because devres manages the allocation's release.

This is a realistic example of why `devm_kzalloc()` is frequently used in platform, I2C, SPI and other device drivers.

## **11. Common memory allocation bugs in kernel drivers**

Understanding the APIs is only half the job. You must also understand the mistakes that cause kernel crashes.

### **11.1 Forgetting to check allocation failure**

Incorrect:

```c
sensor = kzalloc(sizeof(*sensor), GFP_KERNEL);

sensor->temperature = 25;
```

If allocation fails, `sensor` is `NULL`. Dereferencing it can cause a kernel crash.

Correct:

```c
sensor = kzalloc(sizeof(*sensor), GFP_KERNEL);

if (!sensor)
    return -ENOMEM;

sensor->temperature = 25;
```

### **11.2 Memory leak**

Incorrect:

```c
static int my_function(void)
{
    void *buffer;

    buffer = kmalloc(1024, GFP_KERNEL);

    if (!buffer)
        return -ENOMEM;

    return 0;
}
```

The allocated memory is never freed or retained for later use.

Correct:

```c
static int my_function(void)
{
    void *buffer;

    buffer = kmalloc(1024, GFP_KERNEL);

    if (!buffer)
        return -ENOMEM;

    /* Use buffer */

    kfree(buffer);

    return 0;
}
```

In a real driver, you may store the pointer in a device structure and free it when the device is removed.

### **11.3 Use-after-free**

Incorrect:

```c
buffer = kmalloc(1024, GFP_KERNEL);

if (!buffer)
    return -ENOMEM;

kfree(buffer);

buffer[0] = 10;
```

After `kfree()`, the allocation is no longer yours. Accessing it is a use-after-free bug.

A simple defensive practice is:

```c
kfree(buffer);
buffer = NULL;
```

This prevents later accidental use through that particular pointer, although it does not fix other pointers that may refer to the same memory.

### **11.4 Double free**

Incorrect:

```c
kfree(buffer);
kfree(buffer);
```

Freeing the same allocation twice can corrupt allocator metadata and cause serious problems.

Make sure every allocation has a clear owner and a single release path.

### **11.5 Wrong freeing function**

Incorrect:

```c
buffer = vmalloc(1024 * 1024);

kfree(buffer);
```

Correct:

```c
buffer = vmalloc(1024 * 1024);

/* Use buffer */

vfree(buffer);
```

Remember:

| Allocation             | Release                              |
| ---------------------- | ------------------------------------ |
| `kmalloc()`            | `kfree()`                            |
| `kzalloc()`            | `kfree()`                            |
| `kcalloc()`            | `kfree()`                            |
| `vmalloc()`            | `vfree()`                            |
| `kvcalloc()`           | `kvfree()`                           |
| `alloc_pages()`        | `__free_pages()` with matching order |
| `dma_alloc_coherent()` | `dma_free_coherent()`                |

### **11.6 Integer overflow in allocation size**

Suppose you need an array:

```c
buffer = kmalloc(count * sizeof(*buffer), GFP_KERNEL);
```

If `count` is very large, the multiplication could overflow.

Use:

```c
buffer = kmalloc_array(count, sizeof(*buffer), GFP_KERNEL);
```

For zero-initialized arrays:

```c
buffer = kcalloc(count, sizeof(*buffer), GFP_KERNEL);
```

These interfaces handle size multiplication overflow safely.

### **11.7 Sleeping in an atomic context**

Incorrect:

```c
spin_lock(&lock);

buffer = kmalloc(1024, GFP_KERNEL);

spin_unlock(&lock);
```

`GFP_KERNEL` may sleep, but you cannot sleep while holding a spinlock.

If an allocation is genuinely required in that context, use a suitable non-sleeping strategy. Often the better solution is to allocate before taking the spinlock or preallocate memory during device initialization.

## **12. How to debug memory allocation problems**

As a BSP engineer, you will eventually encounter memory allocation failures, leaks, use-after-free errors and memory corruption.

Here are useful debugging facilities.

### **12.1 SLUB debugging**

Depending on kernel configuration and boot parameters, SLUB debugging can help detect:

- Red-zone corruption.
- Object poisoning issues.
- Some use-after-free errors.
- Some allocation/free consistency problems.

Check the kernel configuration:

```bash
grep -E 'CONFIG_SLUB|CONFIG_SLUB_DEBUG' .config
```

### **12.2 Slab information**

```bash
cat /proc/slabinfo
```

Useful for inspecting slab caches and object usage.

### **12.3 Buddy information**

```bash
cat /proc/buddyinfo
```

Useful when investigating higher-order allocation failures.

### **12.4 Memory statistics**

```bash
cat /proc/meminfo
```

Useful fields include:

```plaintext
MemFree
MemAvailable
Slab
SReclaimable
SUnreclaim
VmallocTotal
VmallocUsed
```

### **12.5 Kernel configuration options worth learning**

| Configuration            | Purpose                                   |
| ------------------------ | ----------------------------------------- |
| `CONFIG_SLUB_DEBUG`      | SLUB allocator debugging                  |
| `CONFIG_DEBUG_KMEMLEAK`  | Detect potential kernel memory leaks      |
| `CONFIG_KASAN`           | Detect memory safety errors               |
| `CONFIG_KFENCE`          | Sampled detection of memory safety errors |
| `CONFIG_PAGE_OWNER`      | Track page allocation ownership           |
| `CONFIG_DEBUG_PAGEALLOC` | Help detect invalid page accesses         |

Availability and suitability depend on your architecture, kernel version and performance requirements.

For an embedded target, some debugging options can increase memory usage or affect performance, so they are often enabled in development builds rather than production builds.

## **13. Source code study plan**

Now let's connect everything to the actual kernel source.

| Source file               | What to study                                    |
| ------------------------- | ------------------------------------------------ |
| `include/linux/slab.h`    | `kmalloc()`, `kzalloc()`, `kcalloc()` interfaces |
| `mm/slab_common.c`        | Common slab allocation infrastructure            |
| `mm/slub.c`               | SLUB implementation                              |
| `include/linux/vmalloc.h` | vmalloc interfaces                               |
| `mm/vmalloc.c`            | vmalloc implementation                           |
| `include/linux/gfp.h`     | GFP flags                                        |
| `mm/page_alloc.c`         | Physical page allocation                         |

Run these commands:

**Find kmalloc definitions and interfaces:**

```bash
grep -n "kmalloc" include/linux/slab.h
```

**Explore SLUB:**

```bash
grep -n "kmem_cache_alloc" mm/slub.c
```

**Explore vmalloc:**

```bash
grep -n "vmalloc" mm/vmalloc.c
```

**Explore freeing:**

```bash
grep -n "kfree" mm/slub.c
grep -n "vfree" mm/vmalloc.c
```

**Find GFP definitions:**

```bash
grep -n "GFP_KERNEL" include/linux/gfp_types.h
grep -n "GFP_ATOMIC" include/linux/gfp_types.h
```

The precise header containing GFP definitions can differ across kernel versions.

### **Suggested hands-on exercise**

Take a small driver in your kernel source tree and search for:

```bash
grep -R -n "devm_kzalloc" drivers/
grep -R -n "kmalloc(" drivers/
grep -R -n "vmalloc(" drivers/
```

Pick one driver and investigate:

1. Where is the memory allocated?
2. What structure is being allocated?
3. Why did the developer choose that API?
4. Where is the memory freed?
5. Is it allocated in process context or atomic context?
6. Is the allocation CPU-only or used for DMA?

This is a very useful way to develop real kernel-driver reading skills.

## **14. Chapter 07 summary**

**Remember these relationships**

kmalloc()

Kernel virtual and physical contiguity; memory is not automatically zeroed.

kzalloc()

Like kmalloc, but zero-initializes the allocation.

vmalloc()

Virtual contiguity; physical pages may be scattered.

SLUB

Divides backing pages into smaller kernel objects.

Buddy allocator

Provides physical pages to the memory-management infrastructure.

DMA API

Provides device-appropriate DMA memory and address mappings.

The most important distinction:

`kmalloc()`**&#x20;and&#x20;**`kzalloc()`**&#x20;provide physically contiguous memory, while&#x20;**`vmalloc()`**&#x20;provides virtually contiguous memory.**

Also remember that the choice of GFP flags depends on whether your code is allowed to sleep.

## **15. Chapter 07 knowledge check**

Try these questions to see whether you understand the concepts.

**Chapter 07 quiz**

0 / 6 answered

**1. What is the main difference between kmalloc() and vmalloc()?**

kmalloc is for userspace

kmalloc provides physical contiguity; vmalloc does not guarantee it

vmalloc always uses DMA

There is no difference

**2. What does kzalloc() do?**

Allocates memory and zero-initializes it

Allocates only DMA memory

Allocates virtual memory only

Frees memory

**3. Which allocator commonly services small kmalloc allocations?**

CMA

SLUB

IOMMU

memblock

**4. Which API frees memory allocated by vmalloc()?**

kfree()

\_\_free_pages()

vfree()

dma_free_coherent()

**5. Can you use GFP_KERNEL inside a hard IRQ handler?**

Yes, always

No, because it may sleep

Only for 4 KB allocations

Only on ARM64

**6. Which API is the right starting point for allocating a coherent DMA buffer?**

vmalloc()

kzalloc()

dma_alloc_coherent()

page_address()

Check my answers

## **16. Next chapter**

Chapter 07 completed

# **Chapter 08 — Linux Virtual Memory and Page Tables**

Next, we will go deeper into how Linux maps virtual addresses to physical addresses.

Topics:

1. What is virtual memory and why does Linux need it?
2. User-space versus kernel-space address layout.
3. `mm_struct` and `vm_area_struct`.
4. PGD, P4D, PUD, PMD and PTE.
5. How page-table entries are created.
6. Page faults and demand paging.
7. TLB operation and invalidation.
8. ARM64 page-table implementation.

You can also use a real driver from your kernel tree as a practical exercise: trace its `devm_kzalloc()` or `kmalloc()` allocation, identify its lifetime, and determine whether the allocated memory is ever shared with hardware. That last question is especially important when moving from ordinary driver development to DMA and BSP work.&#x20;
