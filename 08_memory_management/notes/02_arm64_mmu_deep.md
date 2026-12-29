# Topic 02 Deep Dive — ARM64 MMU Sysregs, TLB, and Fault Context

This deep dive extends Topic 02 with privileged ARM64 sysreg reads,
TTBR0/TTBR1/TCR/MAIR/SCTLR/ID_AA64MMFR0, ASID/TLB limitations,
ESR/FAR fault context, and user-space observability.

---

# 1. EL1 Sysregs

ARM64 EL1 kernel code can read system registers:

| Register | Meaning |
|---|---|
| `TTBR0_EL1` | User translation-table base + ASID |
| `TTBR1_EL1` | Kernel translation-table base |
| `TCR_EL1` | Translation control |
| `MAIR_EL1` | Memory attributes |
| `SCTLR_EL1` | System control |
| `ID_AA64MMFR0_EL1` | MMU/translation feature support |
| `VBAR_EL1` | Exception-vector base |
| `ESR_EL1` | Exception syndrome |
| `FAR_EL1` | Fault address |

Normal user space cannot read EL1 registers.

Kernel module code can read some EL1 sysregs. A kernel module is not a
hardware debugger and should not write these registers casually.

---

# 2. TTBR0_EL1

TTBR0_EL1 contains:

- User translation-table base
- ASID bits
- Architecture-specific flags

Linux:

- Switches TTBR0 on process switch.
- Uses ASID to separate user translations.
- Reuses ASID carefully.
- Flushes TLB entries when ASID is reused.

The raw register is architecture/configuration dependent.

Do not extract ASID with a hard-coded bit mask without checking:

- `CONFIG_ARM64_ASID_BITS_8`
- `CONFIG_ARM64_ASID_BITS_16`
- Kernel release
- ARM64 architecture
- TTBR register format

The deep kernel module prints raw TTBR0/TTBR1. It does not guess ASID.

---

# 3. TTBR1_EL1

TTBR1_EL1 contains:

- Kernel translation-table base
- Kernel-specific flags

Linux:

- Uses kernel mappings.
- Shares kernel translations across processes.
- Keeps kernel page-table context.
- Applies KASLR/KASAN/KPTI policy.

TTBR1 is normally kernel. TTBR0 is normally user.

---

# 4. TCR_EL1

TCR_EL1 controls:

- VA size
- Physical address size
- Page granule
- TTBR0/TTBR1 ranges
- Table walk behavior
- Cacheability
- TBI
- ASID size

Linux:

- Configures TCR_EL1.
- Selects 4K/16K/64K granule.
- Selects 4/5-level paging.
- Applies address-space layout.

The raw TCR value is architecture/configuration dependent.

---

# 5. MAIR_EL1

MAIR_EL1 contains memory attribute encodings.

ARM64 PTE `AttrIdx` selects a MAIR entry.

Linux:

- Configures MAIR_EL1.
- Sets PTE AttrIdx.
- Maps Normal/Device memory.
- Applies cacheability attributes.

The hardware MMU applies MAIR. Linux sets PTE/MAIR.

---

# 6. SCTLR_EL1

SCTLR_EL1 controls:

- MMU enable
- Cache enable
- Alignment checking
- WXN
- PAN/PXN feature behavior
- System-control features

Linux:

- Configures SCTLR_EL1.
- Enables MMU.
- Applies kernel hardening.
- Uses PAN/PXN.

The raw SCTLR value is architecture/configuration dependent.

---

# 7. ID_AA64MMFR0_EL1

ID_AA64MMFR0_EL1 reports:

- Physical address size
- VA size
- ASID bits
- TGran4K
- TGran16K
- TGran64K
- Translation-table feature support

Linux:

- Detects CPU features.
- Selects page granule.
- Selects VA/PA support.
- Applies architecture code.

The deep kernel module prints raw `ID_AA64MMFR0_EL1`.

---

# 8. ASID

ASID is hardware address-space identifier.

Linux:

- Assigns ASIDs.
- Reuses ASIDs.
- Flushes TLB on ASID rollover.
- Switches TTBR0.

ASID is not Linux PID.

The raw ASID location depends on:

- `CONFIG_ARM64_ASID_BITS_8`
- `CONFIG_ARM64_ASID_BITS_16`
- TTBR0 register format
- Kernel release

The deep module does not extract ASID.

---

# 9. TLB

The TLB is hardware cache state.

Linux:

- Invalidates TLB after mapping changes.
- Uses ASID-specific invalidation.
- Uses last-level invalidation.
- Uses all-ASID invalidation.
- Uses TLBI instructions.

Normal user space cannot inspect TLB entries.

Kernel code can issue TLBI, but should use architecture helpers.

The deep module does not flush TLB.

---

# 10. ESR_EL1/FAR_EL1

ESR_EL1:

- Exception syndrome
- Fault class
- Instruction/data
- Read/write
- Exception level

FAR_EL1:

- Fault address
- Faulting virtual address

These registers are fault-context specific.

Reading ESR/FAR from a kernel module later can show stale/current state.
The deep module does not read them.

The fault handler reads ESR/FAR in exception context.

---

# 11. Kernel Module

[`examples/02_arm64_mmu_sysregs.c`](../examples/02_arm64_mmu_sysregs.c):

- ARM64-only.
- Reads `TTBR0_EL1`.
- Reads `TTBR1_EL1`.
- Reads `TCR_EL1`.
- Reads `MAIR_EL1`.
- Reads `SCTLR_EL1`.
- Reads `ID_AA64MMFR0_EL1`.
- Reads `VBAR_EL1`.
- Reads `CURRENT_EL`.
- Prints raw values.
- Does not write sysregs.
- Does not flush TLB.
- Does not extract ASID.
- Does not read ESR/FAR.

Build with complete ARM64 kernel source:

```bash
cd examples
make modules
sudo insmod 02_arm64_mmu_sysregs.ko
dmesg | tail
sudo rmmod 02_arm64_mmu_sysregs
```

Current WSL headers lack complete Kbuild.

---

# 12. User-Space Diagnostic

[`examples/02_arm64_mmu_sysregs_user.c`](../examples/02_arm64_mmu_sysregs_user.c):

- Detects architecture.
- Prints page size.
- Prints `AT_HWCAP`.
- Prints `AT_HWCAP2`.
- Reads `/proc/cpuinfo` features.
- Reads `/proc/self/pagemap`.
- Prints virtual address/PFN.
- Prints TTBR/ASID/TLB unavailable.

On x86 WSL:

- Architecture is x86_64.
- ARM64 HWCAP unavailable.
- ARM64 sysregs unavailable.

On ARM64:

- Architecture is aarch64.
- HWCAP printed.
- Page size/pagemap evidence printed.
- EL1 sysregs unavailable.

---

# 13. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| TTBR0 | MMU uses | Linux configures |
| TTBR1 | MMU uses | Linux configures |
| ASID | MMU uses | Linux assigns/reuses |
| TCR | MMU uses | Linux configures |
| MAIR | MMU uses | Linux configures |
| SCTLR | MMU controls | Linux configures |
| ID_AA64MMFR0 | CPU reports | Linux detects |
| TLB | Hardware caches | Linux invalidates |
| ESR/FAR | CPU reports | Linux fault handler |
| VBAR | CPU exception entry | Linux sets |

---

# 14. Review Questions

1. What does TTBR0_EL1 contain?
2. What does TTBR1_EL1 contain?
3. What does TCR_EL1 control?
4. What does MAIR_EL1 contain?
5. What does SCTLR_EL1 control?
6. What does ID_AA64MMFR0_EL1 report?
7. Why is ASID extraction version/config dependent?
8. Why cannot user space read EL1 sysregs?
9. Why does ESR/FAR require fault context?
10. What is the difference between hardware translation and Linux policy?
