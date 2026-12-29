# Topic 13 — Swapping and zswap

## Learning Goal

Understand anonymous-page swap-out/swap-in, swap entries, swap cache,
zswap compression pool, zram, swappiness, and ARM storage/CPU effects.

---

# 1. What Is Swap?

Swap is secondary storage for anonymous memory.

Anonymous pages:

- Heap
- Stack
- Anonymous `mmap`
- Shared memory
- COW pages

Anonymous pages have no file backing.

When memory pressure occurs:

```text
anonymous page
    -> swap-out
    -> swap entry in PTE
    -> storage/compressed pool
```

On access:

```text
swap entry
    -> swap-in
    -> allocate page
    -> load storage/zswap
    -> install PTE
```

---

# 2. Swap Entry

A swap entry replaces a PTE mapping.

The PTE no longer points to a physical page frame. It contains:

- Swap type
- Swap offset
- Swap-entry marker

Linux:

- Allocates swap slot.
- Writes page.
- Replaces PTE.
- Invalidates TLB.
- Handles swap-in fault.

ARM hardware:

- Sees PTE/swap-entry state.
- Raises translation fault on access.
- Does not know swap storage.

---

# 3. Swap Cache

The swap cache stores pages being written to swap.

It prevents:

- Duplicate swap-out.
- Race conditions.
- Multiple writers.
- Lost updates.

The exact swap-cache implementation changes by kernel release.

---

# 4. Swap-Out

Typical swap-out:

```text
reclaim candidate
    -> anonymous page
    -> allocate swap slot
    -> write page to swap
    -> replace PTE with swap entry
    -> free physical page
```

The page may go to:

- Swap partition
- Swap file
- zswap compressed pool
- zram block device

---

# 5. Swap-In

On access:

```text
CPU access
    -> ARM64 translation fault
    -> do_swap_page
    -> find swap entry
    -> allocate page
    -> read zswap/swap
    -> install PTE
    -> retry instruction
```

The fault can be:

- Major if storage I/O required
- Minor if zswap cache hit
- Minor if page already in swap cache

---

# 6. zswap

zswap is a compressed RAM pool for swapped pages.

Flow:

```text
anonymous page
    -> compress
    -> zswap pool
    -> physical RAM
```

On swap-in:

```text
zswap pool
    -> decompress
    -> allocate page
    -> install PTE
```

zswap:

- Uses CPU compression.
- Uses RAM pool.
- Avoids storage I/O for pool hits.
- Can evict compressed pages to backing swap.
- Uses compressor and zpool.

zswap is software compression. ARM hardware does not compress pages.

---

# 7. zram

zram creates a compressed block device in RAM.

Swap can use zram:

```text
anonymous page
    -> swap-out
    -> zram compressed block
```

zram:

- Uses RAM.
- Uses CPU compression.
- Provides swap block device.
- Avoids disk I/O.
- Uses RAM for compressed data.

zram is not the same as zswap:

| Property | zswap | zram |
|---|---|---|
| Type | Front cache for swap | Compressed block device |
| Backing | Can evict to swap | Swap device itself |
| Interface | Kernel swap front-end | Block device |
| Pool | zswap pool | zram disks |

---

# 8. Swappiness

`vm.swappiness` controls tendency to reclaim anonymous pages versus file
pages.

It is Linux policy:

- Higher: more swap tendency
- Lower: less swap tendency
- Zero: avoid swap under some conditions

It does not directly control zswap.

---

# 9. Swap Storage

Swap may use:

- Swap partition
- Swap file
- zram
- zswap backing swap
- NVMe/SSD
- eMMC
- Network storage

ARM embedded systems:

- May have no swap.
- May use zram.
- May use eMMC/SD storage.
- Storage latency affects responsiveness.

ARM server systems:

- May use NVMe/SSD.
- May use large swap.
- NUMA affects swap-in latency.

---

# 10. ARM Hardware Insight

ARM hardware:

- MMU raises fault for swap entry.
- CPU executes compression/decompression.
- Memory controller supplies RAM.
- Storage controller supplies swap I/O.
- Cache hardware affects memory bandwidth.
- Server ARM NUMA affects swap latency.

Linux software:

- Creates swap entries.
- Writes swap storage.
- Uses zswap pool.
- Uses zram.
- Applies swappiness.
- Handles swap-in fault.
- Applies cgroup reclaim.

---

# 11. Observer Example

[`examples/13_swap_zswap_info.c`](../examples/13_swap_zswap_info.c):

- Reads `/proc/swaps`
- Reads `/proc/meminfo`
- Reads `/proc/vmstat`
- Reads `/proc/self/status`
- Reads zswap sysfs parameters
- Reads `/sys/kernel/debug/zswap` if accessible
- Optional `--pageout`
- Uses `MADV_PAGEOUT`
- Prints major-fault delta

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    13_swap_zswap_info.c -o 13_swap_zswap_info
./13_swap_zswap_info
./13_swap_zswap_info --pageout
```

`--pageout` can use swap/zswap. Use only in a disposable VM or system where
swap behavior is understood.

---

# 12. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| Swap entry fault | MMU raises | Linux swap-in |
| Swap storage | Storage controller | Linux swap I/O |
| zswap compression | CPU executes | Linux zswap |
| zram | CPU/storage block | Linux zram |
| Swappiness | Hardware does not decide | Linux policy |
| Swap slot | Hardware does not allocate | Linux swap table |
| Swap cache | Hardware does not know | Linux swap cache |
| Compression pool | Hardware does not create | Linux zswap |

---

# 13. Common Misconceptions

## zswap Is Swap Storage

False. zswap is compressed RAM front cache.

## zram Is zswap

False. zram is a compressed block device.

## Swap-In Always Requires Disk

False. zswap hit can avoid storage I/O.

## Swappiness Controls zswap Directly

False. It controls reclaim tendency.

## Swap Entry Is a Physical Page

False. It is a PTE marker for storage slot.

---

# 14. Review Questions

1. What is a swap entry?
2. What is swap cache?
3. What happens during swap-out?
4. What happens during swap-in?
5. What is zswap?
6. What is zram?
7. What is swappiness?
8. Why can swap-in be a minor fault?
9. Why can ARM embedded systems avoid swap?
10. Who performs compression: ARM hardware or Linux software?

---

# 15. Next Topic

Topic 14 — Compaction and Fragmentation.

After Topic 13:

- Swap entries/swap-in/out are clear.
- zswap/zram/swappiness are clear.
- ARM storage/CPU effects are clear.
- The next topic follows physical fragmentation and compaction.
