# Topic 10 — `ioremap`, Device Memory, and DMA Mapping

## Learning Goal

Understand CPU physical addresses, DMA/bus addresses, IOVA, MMIO,
`ioremap`, coherent DMA, streaming DMA, cache maintenance, and ARM
SMMU/IOMMU.

---

# 1. Address Types Revisited

The same memory can have different addresses:

| Address | Used by |
|---|---|
| CPU virtual | CPU instructions |
| CPU physical | CPU/MMU physical address |
| DMA/bus address | DMA device |
| IOVA | Device through IOMMU/SMMU |
| MMIO physical | Device register |
| Kernel virtual I/O | Kernel `ioremap` access |

They are not interchangeable.

---

# 2. MMIO and `ioremap`

Device registers are memory-mapped I/O.

The hardware register has a physical address:

```text
0x40010000
```

The kernel maps it into kernel virtual address space:

```text
kernel virtual address
    -> MMU
    -> physical MMIO address
    -> device register
```

`ioremap`:

- Maps device physical address into kernel virtual space.
- Does not allocate RAM.
- Applies Device memory attributes.
- Returns a kernel virtual I/O address.

`iounmap` removes the mapping.

## Managed Mapping

Platform drivers should prefer:

```c
devm_ioremap_resource(&pdev->dev, res);
```

It:

- Gets resource.
- Checks resource.
- Maps it.
- Registers managed cleanup.

Direct `ioremap(phys, size)` is for code that already has a validated physical
address and cleanup policy.

---

# 3. ARM Memory Attributes

ARM64 memory attributes distinguish:

- Normal cacheable RAM
- Normal non-cacheable RAM
- Device memory
- Strict device ordering

MMIO should use Device memory attributes.

Ordinary RAM should use Normal cacheable attributes.

Linux:

- Sets memory attributes in page-table entries.
- Uses `ioremap` architecture code.
- Uses `ioremap_wc` for write-combined memory.
- Uses `ioremap_cache` only for specific hardware.

The ARM MMU enforces memory attributes. Linux selects them.

---

# 4. DMA Address

A DMA device uses a DMA/bus address.

On a simple system:

```text
DMA address == CPU physical address
```

On modern systems:

```text
DMA address == IOVA
    -> SMMU/IOMMU
    -> CPU physical address
```

The DMA address may have:

- Address-width limits
- Alignment requirements
- IOMMU translation
- Bounce-buffer requirement
- Cache-coherency behavior

---

# 5. IOVA and SMMU/IOMMU

IOVA means I/O virtual address.

ARM SMMU:

```text
device DMA address / IOVA
    -> SMMU translation
    -> CPU physical address
    -> DRAM
```

The SMMU:

- Translates device addresses.
- Isolates devices.
- Supports stream IDs.
- Supports page tables.
- Supports IOVA domains.
- Can map scattered physical pages.

Linux:

- Creates IOMMU domains.
- Maps IOVA to physical pages.
- Applies device DMA policy.
- Uses DMA API.

Hardware performs translation. Linux creates mappings.

---

# 6. Coherent DMA

Coherent DMA allocation:

```c
cpu_addr = dma_alloc_coherent(dev, size,
                              &dma_handle,
                              GFP_KERNEL);
```

Properties:

- CPU and device see coherent memory.
- DMA handle is device DMA address.
- Allocation is DMA-safe.
- CPU virtual address is kernel virtual.
- Memory may be physically contiguous.
- Cache coherency may be hardware-managed.

`dma_free_coherent` frees it.

Use coherent DMA for:

- Control rings
- Descriptors
- Shared status blocks
- Long-lived device communication

---

# 7. Streaming DMA

Streaming DMA maps CPU memory for one transfer:

```c
dma_handle = dma_map_single(dev, cpu_addr,
                            size, DMA_TO_DEVICE);
```

Properties:

- CPU memory already exists.
- DMA API creates device mapping.
- Mapping has direction.
- Mapping lifetime is transfer lifetime.
- `dma_sync_*` maintains cache state.
- `dma_unmap_single` removes mapping.

Directions:

- `DMA_TO_DEVICE`
- `DMA_FROM_DEVICE`
- `DMA_BIDIRECTIONAL`

Streaming DMA is often used for:

- Packet buffers
- Disk I/O
- Temporary transfer buffers

---

# 8. Cache Coherency

ARM cache hardware:

- Caches CPU memory accesses.
- May contain dirty data.
- May hold stale device-visible data.

DMA coherency:

- Hardware-managed coherency
- Software cache maintenance
- Non-coherent DMA
- Write-back/write-through attributes

For streaming DMA:

```text
CPU writes buffer
    -> dma_sync_single_for_device
    -> device reads DMA

device writes buffer
    -> dma_sync_single_for_cpu
    -> CPU reads
```

The DMA API abstracts architecture differences. The driver must choose the
correct direction and sync points.

---

# 9. Bounce Buffer

A bounce buffer is temporary memory used when:

- Device address width is limited.
- IOMMU/SMMU mapping is unavailable.
- Device cannot access original physical memory.
- DMA alignment is incompatible.

Linux:

- Allocates bounce buffer.
- Copies data.
- Maps bounce buffer for device.
- Copies back for device-to-CPU.

ARM hardware:

- DMA engine/SMMU uses actual device address.

Linux software:

- Chooses bounce-buffer policy.

---

# 10. `ioremap` Versus DMA

| API | Purpose |
|---|---|
| `ioremap` | Map device register/MMIO physical address |
| `dma_alloc_coherent` | Allocate CPU/device coherent DMA memory |
| `dma_map_single` | Map CPU memory for streaming DMA |
| `dma_map_sg` | Map scatter/gather pages |
| `dma_sync_*` | Maintain cache coherency |
| `dma_unmap_*` | Remove DMA mapping |

`ioremap` is not a DMA allocation API.

`dma_alloc_coherent` is not a device-register mapping API.

---

# 11. ARM Hardware Insight

ARM hardware:

- MMU translates CPU virtual addresses.
- SMMU/IOMMU translates device IOVA.
- DMA engine uses bus/DMA address.
- Cache hardware performs cache operations.
- Device memory attributes enforce MMIO behavior.
- DMA address-width limits affect mapping.

Linux software:

- Maps MMIO with `ioremap`.
- Creates DMA mappings.
- Configures IOMMU domains.
- Chooses coherent/streaming DMA.
- Performs sync operations.
- Applies bounce-buffer policy.

---

# 12. Platform Driver Example

[`examples/10_dma_mapping_demo.c`](../examples/10_dma_mapping_demo.c) is an
educational platform driver.

It demonstrates:

- `platform_get_resource`
- `devm_ioremap_resource`
- `dma_alloc_coherent`
- `dma_free_coherent`
- `kmalloc` CPU buffer
- `dma_map_single`
- `dma_sync_single_for_device`
- `dma_sync_single_for_cpu`
- `dma_unmap_single`
- `DMA_MAPPING_ERROR`
- Managed cleanup

The device resource is hypothetical.

The driver is not a real hardware driver.

Build with complete kernel source:

```bash
cd examples
make modules
```

Current WSL headers lack complete Kbuild.

---

# 13. Direct `ioremap` Warning

Direct `ioremap`:

```c
base = ioremap(phys_addr, size);
```

is valid only when:

- Physical address is validated.
- Resource is known.
- Mapping lifetime is managed.
- `iounmap` is called.
- Memory attributes are correct.
- Architecture supports the mapping.

Platform drivers should use resource APIs and devres.

---

# 14. Common Misconceptions

## DMA Address Is CPU Physical Address

False. It may be IOVA/bus address.

## `ioremap` Allocates RAM

False. It maps device physical address.

## `dma_alloc_coherent` Maps Device Registers

False. It allocates coherent DMA memory.

## `dma_map_single` Makes CPU Memory Coherent

False. It creates streaming DMA mapping; sync is required.

## SMMU Removes DMA Address-Width Limits

Not always. IOVA width and SMMU configuration matter.

---

# 15. Review Questions

1. What is MMIO?
2. What does `ioremap` do?
3. What is IOVA?
4. What is coherent DMA?
5. What is streaming DMA?
6. Why is `dma_sync_*` needed?
7. What is a bounce buffer?
8. Who performs SMMU translation?
9. Who creates IOMMU mappings?
10. Why is `ioremap` not a DMA allocation API?

---

# 16. Next Topic

Topic 11 — Page Cache and File-Backed Memory.

After Topic 10:

- CPU/DMA/IOVA/MMIO address types are clear.
- `ioremap` and DMA APIs are clear.
- ARM SMMU/cache-coherency roles are clear.
- The next topic moves to file-backed page cache memory.
