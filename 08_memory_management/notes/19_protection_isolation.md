# Topic 19 — Protection, Isolation, and Kernel Hardening

## Learning Goal

Understand ARM64 XN/PXN/PAN, execute/read/write permissions,
kernel/user isolation, KASLR, KASAN/KFENCE/KMSAN, kernel page-table
isolation, SMMU/DMA isolation, and Linux hardening policy.

---

# 1. Memory Protection

Memory protection controls:

- Read
- Write
- Execute
- User/kernel access
- Privileged access
- Device memory
- DMA device access

ARM hardware:

- Enforces PTE permissions.
- Raises permission fault.
- Applies XN/PXN.
- Applies PAN.
- Applies memory attributes.

Linux:

- Sets PTE permissions.
- Applies VMA policy.
- Sets kernel/user mappings.
- Configures KASLR.
- Configures IOMMU domains.

---

# 2. NX/XN

NX on x86 and XN on ARM means execute-never.

ARM64:

- UXN: user execute-never
- PXN: privileged execute-never
- XN: execute-never in device/normal mapping

Linux:

- Marks stack/data mappings non-executable.
- Marks kernel data non-executable.
- Marks device memory non-executable.
- Applies page-table permissions.

Hardware enforces execute-never.

---

# 3. PAN

PAN means Privileged Access Never.

ARM64 PAN:

- Prevents EL1 kernel from accessing EL0 user mappings.
- Requires explicit PAN disable for user access.
- Reduces kernel/user confusion attacks.

Linux:

- Uses `uaccess` helpers.
- Temporarily disables PAN for copy_from_user/copy_to_user.
- Applies kernel/user access rules.

PAN is hardware. Linux software uses `uaccess`.

---

# 4. PXN

PXN means Privileged Execute Never.

ARM64 PXN:

- Prevents privileged code from executing user mappings.
- Reduces privilege escalation.

Linux:

- Sets user mappings PXN.
- Sets kernel mappings appropriate.
- Applies execute permission.

---

# 5. Kernel/User Isolation

Kernel/user isolation:

- TTBR0 user mappings
- TTBR1 kernel mappings
- ASID user context
- Privilege levels EL0/EL1
- Kernel page-table isolation
- PAN/PXN
- KASLR
- Execute-never

Linux:

- Uses separate page tables/context.
- Sets kernel/user permissions.
- Applies KPTI.
- Handles user access.

ARM hardware:

- Enforces MMU/privilege.
- Uses TTBR0/TTBR1.
- Uses ASID.
- Raises faults.

---

# 6. Kernel Page-Table Isolation

KPTI:

- Separates user/kernel page tables.
- Reduces Meltdown-style exposure.
- Uses minimal kernel mappings for user mode.
- Switches page tables on user/kernel boundary.
- Adds context-switch cost.

KPTI is Linux software policy.

ARM64 may use different mitigations/configurations.

---

# 7. KASLR

KASLR randomizes kernel address layout.

Benefits:

- Harder kernel address prediction.
- Reduces fixed-address exploit reliability.

Costs:

- Relocation/runtime setup.
- Debugging difficulty.
- Limited entropy.
- Architecture-specific constraints.

ARM hardware:

- Performs MMU translation.
- Does not randomize layout.

Linux:

- Chooses random kernel offset.
- Relocates kernel.
- Configures page tables.
- Applies KASLR.

---

# 8. KASAN

KASAN detects memory bugs:

- Out-of-bounds
- Use-after-free
- Invalid free
- Shadow-memory checks

KASAN:

- Uses shadow memory.
- Adds instrumentation.
- Increases memory/CPU cost.
- Is debugging/testing.

ARM64 KASAN:

- Uses ARM64 shadow mapping.
- Uses kernel page-table layout.
- Can affect address-space layout.

---

# 9. KFENCE

KFENCE:

- Samples allocations.
- Uses guard pages.
- Detects out-of-bounds/use-after-free.
- Lower overhead than KASAN.
- Sampling-based.

KFENCE is Linux software.

ARM hardware:

- MMU raises guard-page fault.
- Linux reports fault.

---

# 10. KMSAN

KMSAN detects uninitialized memory:

- Kernel uninitialized reads.
- Shadow state.
- Instrumentation.
- Debug/testing.

KMSAN is Linux software.

ARM hardware:

- Executes instructions.
- MMU translates.
- Does not detect uninitialized memory.

---

# 11. SMMU/IOMMU Isolation

SMMU/IOMMU:

- Isolates device DMA.
- Creates IOVA domains.
- Maps device address to physical RAM.
- Prevents unauthorized device access.
- Supports stream IDs.

Linux:

- Creates IOMMU domains.
- Maps device IOVA.
- Applies DMA policy.
- Configures device isolation.

ARM hardware:

- SMMU performs translation.
- Device DMA uses IOVA.
- SMMU enforces domain.

---

# 12. DMA Isolation

DMA isolation:

- Device can access only mapped IOVA.
- IOMMU prevents unauthorized physical memory.
- Coherent DMA allocation.
- Streaming DMA mapping.
- Bounce buffer.

Without IOMMU:

- DMA device can access physical address.
- Device isolation is weaker.
- DMA address-width limits.

---

# 13. User-Space Permission Probe

[`examples/19_protection_probe.c`](../examples/19_protection_probe.c):

- `mmap` anonymous page
- `mprotect(PROT_READ)`
- `mprotect(PROT_READ | PROT_WRITE)`
- `mprotect(PROT_NONE)`
- Restore permissions
- `/proc/self/maps` parsing
- `/proc/self/status`
- Architecture detection

The program cannot read ARM PAN/PXN/XN hardware state.

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    19_protection_probe.c -o 19_protection_probe
./19_protection_probe
```

---

# 14. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| XN/PXN | MMU enforces | Linux sets PTE |
| PAN | Hardware prevents kernel user access | Linux uaccess |
| KASLR | Hardware translates | Linux randomizes |
| KPTI | Hardware uses tables | Linux separates |
| KASAN | Hardware raises fault | Linux shadow/instrument |
| KFENCE | MMU guard fault | Linux sampling |
| KMSAN | Hardware executes | Linux shadow |
| SMMU isolation | SMMU hardware | Linux IOMMU domain |
| DMA isolation | Device/SMMU | Linux DMA API |

---

# 15. Common Misconceptions

## NX Is a Linux Feature

NX/XN is hardware permission; Linux sets PTE.

## PAN Is a Linux Kernel Flag

PAN is ARM hardware state; Linux uses `uaccess`.

## KASAN Is a Hardware Feature

False. KASAN is Linux instrumentation/shadow.

## KPTI Is ARM Hardware

False. KPTI is Linux page-table isolation policy.

## SMMU Removes DMA Isolation

False. SMMU provides isolation when configured.

---

# 16. Review Questions

1. What is XN?
2. What is PXN?
3. What is PAN?
4. What is KASLR?
5. What is KPTI?
6. What is KASAN?
7. What is KFENCE?
8. What is KMSAN?
9. What is SMMU isolation?
10. Who sets PTE execute-never?

---

# 17. Next Topic

Topic 20 — Debugging, Profiling, and Review.

After Topic 19:

- ARM XN/PXN/PAN is clear.
- KASLR/KPTI/KASAN/KFENCE/KMSAN are clear.
- SMMU/DMA isolation is clear.
- The next topic integrates debugging/profiling.
