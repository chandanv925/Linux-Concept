# Topic 07 — Zones, NUMA, and Memory Topology

## Learning Goal

Understand Linux physical-memory zones, NUMA nodes, node distance,
memory policy, zone fallback, CPU-to-node topology, and ARM SoC/server
memory differences.

---

# 1. Physical Memory Is Not One Flat Pool

Linux classifies physical memory.

Reasons:

- Some DMA devices cannot address all physical memory.
- Some architectures have high memory.
- NUMA nodes have different latency.
- Zones have different allocation constraints.
- Migration types have different mobility.
- Memory controllers expose topology.

ARM hardware:

- DRAM may occupy one or several physical ranges.
- SoCs may have a single memory controller.
- Server ARM systems may have NUMA nodes.
- DMA engines may have address-width limits.
- SMMU/IOMMU may translate device addresses.

Linux software:

- Creates zones.
- Creates nodes.
- Applies allocation flags.
- Applies NUMA policy.
- Falls back across zones/nodes.

---

# 2. Zones

Common Linux zones:

| Zone | Purpose |
|---|---|
| DMA | Low physical address for old DMA devices |
| DMA32 | 32-bit DMA address range |
| NORMAL | Normal kernel/CPU memory |
| HIGHMEM | High memory on 32-bit systems |
| MOVABLE | Movable pages for compaction/migration |
| DEVICE | Device memory in some configurations |

Exact zones vary by architecture/kernel.

## DMA Zone

Some DMA devices can address only low physical addresses.

Linux allocates from DMA zone with `GFP_DMA`.

ARM64:

- Modern ARM64 DMA devices often have 32/40/48-bit address widths.
- `GFP_DMA`/`GFP_DMA32` selection depends on hardware.
- SMMU/IOMMU can translate device IOVA.
- DMA APIs may use bounce buffers.

## DMA32 Zone

DMA32 covers physical addresses below 4 GiB.

It is used by devices that can address 32-bit physical/bus addresses.

## NORMAL Zone

NORMAL contains ordinary CPU-accessible RAM.

Most kernel allocations use NORMAL.

## HIGHMEM

HIGHMEM exists on 32-bit systems where kernel virtual address space cannot
directly map all physical RAM.

ARM64 has a large virtual address space and normally does not use HIGHMEM
in the same way.

## MOVABLE

MOVABLE contains pages that can be migrated.

It helps:

- Compaction
- Memory hotplug
- Huge-page allocation
- Fragmentation control

---

# 3. Zone Selection

Allocation flags select zone preference:

```text
GFP_DMA
    -> DMA zone

GFP_DMA32
    -> DMA32 zone

GFP_KERNEL
    -> NORMAL / suitable fallback
```

The allocator:

1. Selects node.
2. Builds zonelist.
3. Searches zones in order.
4. Applies watermarks.
5. Reclaims/compacts if needed.
6. Falls back or fails.

Zone fallback can use a larger address range.

---

# 4. NUMA Node

A NUMA node contains:

- CPUs
- Local memory
- Distance to other nodes
- Memory controllers
- Interconnect topology

CPU-to-node:

```text
CPU 0 -> Node 0
CPU 1 -> Node 0
CPU 2 -> Node 1
```

Local memory access is usually faster than remote memory.

ARM server systems:

- Multiple sockets or memory controllers
- NUMA distances
- Remote memory latency
- CPU/memory locality

ARM mobile/embedded SoCs:

- Often single node
- Shared DRAM
- GPU/DMA devices
- SMMU/IOMMU
- No NUMA in many designs

---

# 5. Node Distance

Node distance expresses relative access cost.

Example:

```text
node 0 -> node 0 distance 10
node 0 -> node 1 distance 20
node 1 -> node 0 distance 20
node 1 -> node 1 distance 10
```

Lower distance is better.

Linux:

- Uses distance for node ordering.
- Applies NUMA policy.
- Chooses preferred nodes.
- Falls back to remote nodes.

Hardware:

- Interconnect latency
- Memory controller topology
- Socket/link distance

Linux software policy uses distance. Hardware determines actual latency.

---

# 6. NUMA Memory Policy

Linux memory policy controls page placement.

Policy types:

| Policy | Meaning |
|---|---|
| Default | System/default placement |
| Bind | Allocate only from specified nodes |
| Preferred | Prefer node, fallback |
| Interleave | Distribute across nodes |
| Local | Allocate near current CPU |

APIs:

- `set_mempolicy`
- `get_mempolicy`
- `mbind`
- `migrate_pages`
- `move_pages`

The policy is Linux software. ARM hardware performs memory access after
Linux selects the physical page.

---

# 7. CPU-to-Node and Memory Locality

On NUMA systems:

- A CPU accesses local memory faster.
- Remote memory adds latency.
- Page placement affects performance.
- Scheduling affects memory locality.
- Migration can move pages.

Linux scheduler and NUMA balancing can:

- Move tasks near memory.
- Move pages near tasks.
- Balance load.
- Apply NUMA hints.

The hardware interconnect determines actual cost.

---

# 8. Zone Watermarks

Each zone has watermarks:

- Min
- Low
- High
- Promoted/free

Watermarks control:

- Direct reclaim
- kswapd wakeup
- Allocation fallback
- Memory pressure response

Zone free memory is hardware-independent physical RAM, but Linux policy
determines reclaim behavior.

---

# 9. Allocation Fallback

When preferred zone is short:

```text
preferred zone
    -> fallback zone
    -> remote node
    -> reclaim
    -> compact
    -> fail
```

Fallback depends on:

- GFP flags
- Zone type
- Node mask
- Memory policy
- Watermarks
- Reclaim state

DMA allocation may have strict fallback restrictions.

---

# 10. ARM Hardware Insight

ARM hardware topology:

- A mobile SoC often has one DRAM controller/node.
- A server ARM system may have multiple sockets/nodes.
- A DMA engine may have low address-width.
- SMMU/IOMMU can translate device IOVA.
- Cache coherency can affect DMA and NUMA.
- Memory controllers determine bandwidth/latency.

Linux:

- Creates zones for address constraints.
- Creates NUMA nodes for topology.
- Applies memory policy.
- Uses DMA APIs.
- Uses SMMU/IOMMU mappings.

---

# 11. User-Space Observer

[`examples/07_zone_numa_info.c`](../examples/07_zone_numa_info.c) reads:

- `/proc/zoneinfo`
- `/sys/devices/system/node/node*/distance`
- `/sys/devices/system/node/node*/cpumap`
- `/sys/devices/system/node/node*/meminfo`
- `/proc/self/numa_maps`
- Current CPU with `sched_getcpu`

Build and run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    07_zone_numa_info.c -o 07_zone_numa_info
./07_zone_numa_info
```

The program is diagnostic. A single-node WSL environment may show only
`node0`.

---

# 12. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| DRAM range | Memory controller/interconnect | Linux zone/node |
| DMA address width | Device/SMMU hardware | Linux DMA API/GFP |
| NUMA latency | Interconnect hardware | Linux distance/policy |
| CPU-to-node | Hardware topology | Linux sysfs/node maps |
| Zone fallback | Hardware does not decide | Linux zonelist |
| Memory policy | Hardware does not decide | Linux bind/preferred/interleave |
| Zone watermark | Hardware does not decide | Linux reclaim policy |
| SMMU IOVA | SMMU hardware | Linux IOMMU mapping |

---

# 13. Common Misconceptions

## Zone Is a NUMA Node

False. Zones classify physical address ranges; nodes represent topology.

## DMA Zone Is a Device

False. DMA zone is a Linux physical-memory classification.

## NUMA Means Multiple CPUs

False. NUMA means multiple memory/locality domains.

## ARM64 Has No NUMA

False. ARM64 server systems can use NUMA.

## SMMU Removes DMA Address-Width Limits

Not always. SMMU can translate IOVA, but hardware/IOMMU configuration and
address width still matter.

---

# 14. Review Questions

1. What is a zone?
2. What is a NUMA node?
3. What is node distance?
4. What is `GFP_DMA`?
5. What is DMA32?
6. What is zone fallback?
7. What is bind policy?
8. What is preferred policy?
9. What is interleave policy?
10. Why can ARM mobile SoC be one-node?

---

# 15. Next Topic

Topic 08 — SLAB, SLUB, SLOB, and `kmalloc`.

After Topic 07:

- Zones and nodes are clear.
- NUMA/locality policy is clear.
- ARM DMA/NUMA hardware differences are clear.
- The next topic moves from physical page frames to small kernel objects.
