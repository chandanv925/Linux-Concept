# Topic 08 — SLAB, SLUB, SLOB, and `kmalloc`

## Learning Goal

Understand kernel object caches, SLAB/SLUB/SLOB differences, `kmalloc`
size classes, alignment, per-CPU freelists, and ARM cache-line effects.

---

# 1. Why Kernel Object Caches?

Kernel code repeatedly allocates:

- Task structures
- Inodes
- Dentries
- Skbuffs
- File structures
- Network buffers
- Driver objects

General page allocation is too expensive for many small objects.

The slab allocator:

- Reuses fixed-size objects.
- Tracks object initialization.
- Reduces allocator overhead.
- Improves cache locality.
- Controls alignment.
- Supports constructor/destructor.
- Uses per-CPU caches.

`kmalloc` is the common general-purpose kernel allocation API.

---

# 2. SLAB, SLUB, SLOB

## SLAB

SLAB is the older allocator design.

Properties:

- Cache of objects.
- Slabs of pages.
- Per-CPU caches.
- Detailed per-cache metadata.
- Multiple lists: full, partial, empty.
- Historical Linux default.

## SLUB

SLUB is the common modern allocator.

Properties:

- Simplified metadata.
- Per-CPU freelists.
- Reduced memory overhead.
- `kmalloc` size classes.
- Slab pages with object metadata.
- Debug/poison support.
- Common default on modern Linux.

## SLOB

SLOB is a small/simple allocator.

Properties:

- Small memory footprint.
- Simple first-fit behavior.
- Embedded/minimal systems.
- Not common for general server/desktop kernels.

The kernel configuration selects the allocator. Exact availability varies.

---

# 3. Cache

A `kmem_cache` is a cache for a fixed-size object.

Example:

```c
cache = kmem_cache_create("my_object",
                          sizeof(struct my_object),
                          0,
                          SLAB_HWCACHE_ALIGN,
                          NULL);
```

The cache:

- Allocates object-sized slots.
- Reuses freed objects.
- Applies alignment.
- Can use constructor/destructor.
- Tracks statistics.

`kmem_cache_alloc` obtains one object.

`kmem_cache_free` returns it.

---

# 4. Slab Page

A slab page contains multiple object slots.

Example:

```text
slab page
    -> object 0
    -> object 1
    -> object 2
    -> object 3
    -> metadata/freelist
```

The object size is fixed.

The slab allocator:

- Allocates a page from the buddy allocator.
- Divides it into objects.
- Tracks free objects.
- Returns objects to the cache.

The buddy allocator supplies physical pages. SLUB divides those pages into
small objects.

---

# 5. `kmalloc`

`kmalloc` allocates a small kernel buffer.

```c
ptr = kmalloc(size, GFP_KERNEL);
```

`kfree` frees it:

```c
kfree(ptr);
```

`kmalloc`:

- Uses size classes.
- Returns cache-line/alignment suitable memory.
- May use a slab cache.
- May use page allocator for large sizes.
- Returns kernel virtual address.
- Does not guarantee DMA physical continuity.

The exact size-class table changes by kernel release.

---

# 6. Size Classes

`kmalloc` uses size classes.

Example:

```text
8
16
32
64
128
256
512
1024
2048
4096
...
```

A request of 70 bytes may use a 128-byte size class.

This creates internal fragmentation.

The exact classes depend on:

- Kernel configuration
- Architecture
- Page granule
- SLUB configuration

---

# 7. Per-CPU Freelist

SLUB uses per-CPU freelists.

CPU 0:

```text
CPU0 freelist -> objects
```

CPU 1:

```text
CPU1 freelist -> objects
```

Benefits:

- Fast allocation/free.
- Less lock contention.
- Better cache locality.

The per-CPU freelist can be refilled from shared slab lists.

---

# 8. Alignment

Alignment matters for:

- CPU instruction requirements
- DMA
- Cache-line behavior
- Object layout
- Atomic operations
- Vector instructions

`kmem_cache_create` supports flags:

- `SLAB_HWCACHE_ALIGN`
- `SLAB_CACHE_DMA`
- `SLAB_PANIC`
- `SLAB_TYPESAFE_BY_RCU`

Exact flags change by kernel release.

`kmalloc` alignment is suitable for common kernel use.

---

# 9. ARM Hardware Insight

ARM64 cache-line size:

- Affects `SLAB_HWCACHE_ALIGN`.
- Affects object separation.
- Affects false sharing.
- Affects per-CPU cache locality.

ARM64 alignment:

- Atomic operations require correct alignment.
- Vector instructions may require alignment.
- DMA buffers may require cache-line alignment.
- Device memory may require strict attributes.

ARM hardware:

- Cache hardware performs cache-line operations.
- DMA engine may require aligned physical addresses.
- SMMU/IOMMU translates device IOVA.

Linux software:

- Creates cache objects.
- Applies alignment flags.
- Uses size classes.
- Uses per-CPU freelists.
- Calls buddy allocator for slab pages.

---

# 10. `kmalloc` Versus `vmalloc`

| API | Physical continuity | Virtual continuity | Typical use |
|---|---|---|---|
| `kmalloc` | Usually contiguous | Yes | Small kernel buffers |
| `vmalloc` | Not guaranteed | Yes | Large virtual buffers |
| `alloc_pages` | Contiguous order | Yes direct mapping | Physical page frames |
| `kvmalloc` | Best effort | Yes | Flexible allocation |

`kmalloc` is not a DMA allocation API.

For DMA:

- Use DMA APIs.
- Use coherent or streaming mapping.
- Use SMMU/IOMMU policy.

---

# 11. Kernel Module Example

[`examples/08_kmalloc_cache.c`](../examples/08_kmalloc_cache.c) is a loadable
kernel module.

It:

- Creates `kmem_cache` with `kmem_cache_create`.
- Allocates one object with `kmem_cache_alloc`.
- Allocates a buffer with `kmalloc`.
- Prints pointers.
- Holds allocations until unload.
- Frees with `kmem_cache_free` and `kfree`.
- Destroys cache on unload.

Build with complete kernel source:

```bash
cd examples
make modules
sudo insmod 08_kmalloc_cache.ko
dmesg | tail
cat /proc/slabinfo
sudo rmmod 08_kmalloc_cache
dmesg | tail
```

Current WSL headers lack a complete Kbuild Makefile.

---

# 12. User-Space Slab Observer

[`examples/08_slabinfo.c`](../examples/08_slabinfo.c) reads:

- `/proc/slabinfo`
- `/sys/kernel/slab`

Build/run:

```bash
cd examples
make 08_slabinfo
./08_slabinfo
```

The observer cannot inspect SLUB internal freelists.

---

# 13. Common Misconceptions

## `kmalloc` Is a Physical Allocator

False. It returns a kernel virtual address backed by physical pages.

## `kmalloc` Always Uses Buddy Directly

False. It uses slab caches/size classes, then buddy for pages.

## SLAB and SLUB Are the Same

False. They are different allocator designs.

## `kmem_cache` Is a CPU Cache

False. It is a kernel object cache.

## `kfree` Knows the Allocation Size

It uses allocation metadata/cache information.

---

# 14. Review Questions

1. What is a slab cache?
2. What is the difference between SLAB and SLUB?
3. What is SLOB?
4. What is `kmalloc` size class?
5. Why does `kmalloc` create internal fragmentation?
6. What is a per-CPU freelist?
7. What is `SLAB_HWCACHE_ALIGN`?
8. Why is `kmalloc` not a DMA allocation API?
9. What supplies pages to SLUB?
10. What is the difference between `kmem_cache` and CPU cache?

---

# 15. Next Topic

Topic 09 — Allocation API Selection.

After Topic 08:

- SLAB/SLUB/SLOB are clear.
- `kmalloc`/`kfree` size-class behavior is clear.
- ARM cache-line/alignment effects are clear.
- The next topic compares allocation APIs and physical/virtual continuity.
