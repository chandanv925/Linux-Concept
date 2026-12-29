/*
 * Educational kernel virtual/physical/PFN conversion module.
 *
 * Usage:
 *   sudo insmod 01_kernel_address_types.ko
 *   dmesg | tail
 *   sudo rmmod 01_kernel_address_types
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/mm.h>
#include <linux/io.h>

static void *kmalloc_ptr;
static void *vmalloc_ptr;

static int __init kernel_address_types_init(void)
{
    struct page *kmalloc_page;
    struct page *vmalloc_page;
    phys_addr_t kmalloc_phys;
    unsigned long kmalloc_pfn;
    unsigned long vmalloc_pfn;
    void *phys_virt;

    kmalloc_ptr = kmalloc(256, GFP_KERNEL);
    if (!kmalloc_ptr) {
        pr_err("01_kernel_address_types: kmalloc failed\n");
        return -ENOMEM;
    }

    vmalloc_ptr = vmalloc(1U << 20);
    if (!vmalloc_ptr) {
        pr_err("01_kernel_address_types: vmalloc failed\n");
        kfree(kmalloc_ptr);
        kmalloc_ptr = NULL;
        return -ENOMEM;
    }

    kmalloc_phys = virt_to_phys(kmalloc_ptr);
    phys_virt = phys_to_virt(kmalloc_phys);
    kmalloc_page = virt_to_page(kmalloc_ptr);
    kmalloc_pfn = page_to_pfn(kmalloc_page);
    vmalloc_page = vmalloc_to_page(vmalloc_ptr);
    vmalloc_pfn = vmalloc_page ? page_to_pfn(vmalloc_page) : 0;

    pr_info("01_kernel_address_types: kmalloc=%px "
            "phys=%pap phys_to_virt=%px\n",
            kmalloc_ptr, &kmalloc_phys, phys_virt);
    pr_info("01_kernel_address_types: kmalloc_page=%px "
            "pfn=%lu pfn_to_page=%px page_address=%px\n",
            kmalloc_page, kmalloc_pfn,
            pfn_to_page(kmalloc_pfn),
            page_address(kmalloc_page));
    pr_info("01_kernel_address_types: vmalloc=%px "
            "first_page=%px pfn=%lu\n",
            vmalloc_ptr, vmalloc_page, vmalloc_pfn);
    pr_info("01_kernel_address_types: virt_to_phys(vmalloc) "
            "is not a valid generic conversion\n");

    return 0;
}

static void __exit kernel_address_types_exit(void)
{
    if (vmalloc_ptr) {
        vfree(vmalloc_ptr);
        vmalloc_ptr = NULL;
    }

    if (kmalloc_ptr) {
        kfree(kmalloc_ptr);
        kmalloc_ptr = NULL;
    }

    pr_info("01_kernel_address_types: freed\n");
}

module_init(kernel_address_types_init);
module_exit(kernel_address_types_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational kernel virtual/physical/PFN conversion");
