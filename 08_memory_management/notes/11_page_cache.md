# Topic 11 — Page Cache and File-Backed Memory

## Learning Goal

Understand file-backed `mmap`, page cache/folio lookup, file faults,
readahead, fault-around, dirty pages, writeback, shared/private mapping,
DAX, and ARM cache/DMA effects.

---

# 1. Page Cache

The page cache stores file data in memory pages/folios.

It is used by:

- File reads
- File writes
- File-backed `mmap`
- Readahead
- Writeback
- Filesystem buffering

The page cache is Linux software. ARM hardware does not know about it.

The CPU MMU maps virtual addresses to physical pages. The page cache
decides which file page is represented by that physical page.

---

# 2. `struct page` and Folio

Linux uses:

- `struct page` for physical page metadata
- `struct folio` as a multi-page/file page abstraction
- Page cache trees/xarrays for lookup
- File offset for mapping

The exact API changes by kernel release.

A page cache page:

- Represents file offset/data
- Can be dirty
- Can be locked
- Can be referenced
- Can be writeback
- Can be mapped by user processes

---

# 3. File-Backed `mmap`

Example:

```c
fd = open("file", O_RDWR);
ptr = mmap(NULL, length,
           PROT_READ | PROT_WRITE,
           MAP_SHARED,
           fd, 0);
```

This creates a file-backed VMA.

The virtual address is not the file offset. Linux:

1. Finds file-backed VMA.
2. Computes file offset.
3. Looks in page cache.
4. Loads file page if absent.
5. Installs PTE.
6. Retries CPU instruction.

---

# 4. File Fault

Typical file fault:

```text
CPU access
    -> ARM64 MMU fault
    -> Linux VMA lookup
    -> file-backed fault handler
    -> page cache lookup
    -> load file page
    -> install PTE
    -> retry
```

Functions:

- `filemap_fault`
- `filemap_map_pages`
- `filemap_get_page`
- `find_get_page`
- `folio_lock`
- `folio_wait_stable`

Exact names change by kernel release.

---

# 5. Page Cache Hit

If page cache contains the file page:

- Linux finds it.
- Linux maps it into user page tables.
- Fault can be minor.
- No disk I/O.

If page cache misses:

- Linux reads storage.
- Fault can be major.
- Disk I/O is required.

Major/minor is about storage I/O, not file size.

---

# 6. Readahead

Readahead predicts future file reads.

Linux may:

- Read adjacent pages.
- Populate page cache.
- Reduce future major faults.
- Increase memory usage.
- Increase I/O bandwidth.

Readahead is Linux policy. ARM hardware does not perform readahead.

---

# 7. Fault-Around

Fault-around maps multiple nearby pages on one fault.

Benefits:

- Fewer faults.
- Better sequential access.
- Better page-cache locality.

Costs:

- Unneeded pages loaded.
- More memory pressure.
- More I/O.

The file system/page cache decides policy.

---

# 8. Dirty Page and Writeback

For `MAP_SHARED` file-backed mapping:

- A user write changes page cache page.
- Page becomes dirty.
- Writeback writes it to storage.
- `msync` requests synchronization.
- `fsync`/`fdatasync` have file-level semantics.

For `MAP_PRIVATE`:

- A write creates private copy-on-write page.
- File is not changed by normal write.
- Mapping is private.

For `MAP_SHARED`:

- Write is visible to other mappings.
- File-backed page is shared.
- Writeback may persist changes.

---

# 9. `MAP_PRIVATE` Versus `MAP_SHARED`

| Property | MAP_PRIVATE | MAP_SHARED |
|---|---|---|
| Write | Copy-on-write private page | Shared file page |
| File changed | No normal write | Yes after writeback |
| Other process | Does not see write | Sees shared mapping |
| Page cache | Private COW page | Shared page cache |
| `msync` | Limited effect | Synchronize shared mapping |

The hardware MMU raises COW fault. Linux decides private/shared policy.

---

# 10. DAX

DAX, or direct access, maps persistent memory/storage directly.

Properties:

- Bypasses page cache.
- Direct mapping to persistent memory.
- No normal page-cache page.
- Storage-specific consistency.
- Different fault behavior.

DAX is software/filesystem policy. ARM hardware performs MMU translation.

---

# 11. ARM Cache/DMA Insight

ARM hardware:

- Cache hardware caches CPU accesses.
- DMA engine uses DMA address.
- SMMU/IOMMU translates IOVA.
- Cache coherency affects DMA.

Linux page cache:

- Uses CPU virtual pages.
- Writes/reads file data.
- Coordinates writeback.
- Uses DMA APIs for storage/device I/O.
- Performs cache maintenance through DMA APIs.

Page cache is not ARM cache. ARM cache is hardware cache state.

---

# 12. User-Space Example

[`examples/11_page_cache_mmap.c`](../examples/11_page_cache_mmap.c)
demonstrates:

- Temporary file
- `ftruncate`
- `pwrite`
- File-backed `mmap`
- `MAP_SHARED`
- `msync`
- `mincore`
- `madvise(MADV_DONTNEED)`
- `posix_fadvise(POSIX_FADV_DONTNEED)`
- `getrusage` minor/major counters

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    11_page_cache_mmap.c -o 11_page_cache_mmap
./11_page_cache_mmap
```

The major/minor delta is environment-dependent.

---

# 13. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| File page cache | Hardware does not know | Linux page cache |
| File fault | MMU raises | Linux filemap fault |
| Readahead | Hardware does not decide | Linux VFS/page cache |
| Dirty page | Hardware does not decide | Linux page flags/writeback |
| MAP_SHARED | Hardware does not know | Linux shared mapping |
| MAP_PRIVATE COW | MMU raises fault | Linux COW policy |
| DAX | Hardware performs MMU | Linux filesystem/DAX |
| ARM cache | Cache hardware | Linux cache maintenance |
| DMA I/O | DMA/SMMU hardware | Linux DMA API |

---

# 14. Common Misconceptions

## Page Cache Is CPU Cache

False. Page cache is Linux RAM page metadata/data. CPU cache is hardware.

## `mmap` Reads the File Immediately

False. File pages may be loaded on fault.

## `MAP_SHARED` Always Writes to Disk Immediately

False. Writeback is delayed.

## `msync` Is the Same as `fsync`

Not exactly. `msync` synchronizes a mapping; `fsync` synchronizes a file
descriptor's data and metadata according to filesystem semantics.

## DAX Uses Page Cache

False. DAX bypasses normal page cache.

---

# 15. Review Questions

1. What is the page cache?
2. What is a folio?
3. What happens on file-backed `mmap` fault?
4. What is a page-cache hit?
5. What is readahead?
6. What is fault-around?
7. What is dirty page/writeback?
8. What is the difference between MAP_SHARED/MAP_PRIVATE?
9. What is DAX?
10. What is the difference between page cache and ARM CPU cache?

---

# 16. Next Topic

Topic 12 — Reclaim, LRU, and Writeback.

After Topic 11:

- File-backed mapping and page cache are clear.
- Dirty/writeback behavior is clear.
- MAP_SHARED/MAP_PRIVATE is clear.
- The next topic moves to reclaim and LRU pressure.
