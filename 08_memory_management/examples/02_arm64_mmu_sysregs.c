/*
 * ARM64 EL1 sysreg read-only module.
 *
 * This module reads sysregs only. It does not write TTBR/TCR/MAIR/SCTLR.
 * It does not flush TLB.
 * It does not extract ASID.
 * It does not read ESR/FAR outside fault context.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/errno.h>

#ifdef CONFIG_ARM64
#include <asm/sysreg.h>
#endif

static int __init arm64_mmu_sysregs_init(void)
{
#ifdef CONFIG_ARM64
    u64 ttbr0 = read_sysreg(ttbr0_el1);
    u64 ttbr1 = read_sysreg(ttbr1_el1);
    u64 tcr = read_sysreg(tcr_el1);
    u64 mair = read_sysreg(mair_el1);
    u64 sctlr = read_sysreg(sctlr_el1);
    u64 mmfr0 = read_sysreg(id_aa64mmfr0_el1);
    u64 vbar = read_sysreg(vbar_el1);
    u64 current_el = read_sysreg(current_el);

    pr_info("02_arm64_mmu_sysregs: current_el=0x%llx\n",
            (unsigned long long)current_el);
    pr_info("02_arm64_mmu_sysregs: ttbr0_el1=0x%llx\n",
            (unsigned long long)ttbr0);
    pr_info("02_arm64_mmu_sysregs: ttbr1_el1=0x%llx\n",
            (unsigned long long)ttbr1);
    pr_info("02_arm64_mmu_sysregs: tcr_el1=0x%llx\n",
            (unsigned long long)tcr);
    pr_info("02_arm64_mmu_sysregs: mair_el1=0x%llx\n",
            (unsigned long long)mair);
    pr_info("02_arm64_mmu_sysregs: sctlr_el1=0x%llx\n",
            (unsigned long long)sctlr);
    pr_info("02_arm64_mmu_sysregs: id_aa64mmfr0_el1=0x%llx\n",
            (unsigned long long)mmfr0);
    pr_info("02_arm64_mmu_sysregs: vbar_el1=0x%llx\n",
            (unsigned long long)vbar);
    pr_info("02_arm64_mmu_sysregs: asid_not_extracted\n");
    pr_info("02_arm64_mmu_sysregs: esr_far_not_read_outside_fault\n");

    return 0;
#else
    pr_err("02_arm64_mmu_sysregs: ARM64 only\n");
    return -ENOTSUPP;
#endif
}

static void __exit arm64_mmu_sysregs_exit(void)
{
    pr_info("02_arm64_mmu_sysregs: unloaded\n");
}

module_init(arm64_mmu_sysregs_init);
module_exit(arm64_mmu_sysregs_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("ARM64 EL1 MMU sysreg read-only demonstration");
