/*
 * Educational kernel allocation API comparison.
 *
 * Usage:
 *   sudo insmod 09_allocation_api_compare.ko
 *   dmesg | tail
 *   sudo rmmod 09_allocation_api_compare
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/mm.h>
#include <linux/gfp.h>
#include <linux/io.h>

#define VMALLOC_SIZE (1U << 20)
#define KVMALLOC_SIZE (2U << 20)

static void *kmalloc_ptr;
static void *vmalloc_ptr;
static void *kvmalloc_ptr;
static struct page *pages;

static int __init allocation_compare_init(void)
{
    phys_addr_t kmalloc_phys;
    struct page *first_vmalloc_page;
    unsigned long pfn;

    kmalloc_ptr = kmalloc(256, GFP_KERNEL);
    if (!kmalloc_ptr) {
        pr_err("09_allocation: kmalloc failed\n");
        return -ENOMEM;
    }

    vmalloc_ptr = vmalloc(VMALLOC_SIZE);
    if (!vmalloc_ptr) {
        pr_err("09_allocation: vmalloc failed\n");
        kfree(kmalloc_ptr);
        kmalloc_ptr = NULL;
        return -ENOMEM;
    }

    pages = alloc_pages(GFP_KERNEL | __GFP_COMP, 2);
    if (!pages) {
        pr_err("09_allocation: alloc_pages failed\n");
        vfree(vmalloc_ptr);
        vmalloc_ptr = NULL;
        kfree(kmalloc_ptr);
        kmalloc_ptr = NULL;
        return -ENOMEM;
    }

    kvmalloc_ptr = kvmalloc(KVMALLOC_SIZE, GFP_KERNEL);
    if (!kvmalloc_ptr) {
        pr_err("09_allocation: kvmalloc failed\n");
        __free_pages(pages, 2);
        pages = NULL;
        vfree(vmalloc_ptr);
        vmalloc_ptr = NULL;
        kfree(kmalloc_ptr);
        kmalloc_ptr = NULL;
        return -ENOMEM;
    }

    kmalloc_phys = virt_to_phys(kmalloc_ptr);
    first_vmalloc_page = vmalloc_to_page(vmalloc_ptr);
    pfn = page_to_pfn(pages);

    pr_info("09_allocation: kmalloc=%px phys=%pap\n",
            kmalloc_ptr, &kmalloc_phys);
    pr_info("09_allocation: vmalloc=%px first_page=%px pfn=%lu\n",
            vmalloc_ptr, first_vmalloc_page,
            first_vmalloc_page ? page_to_pfn(first_vmalloc_page) : 0);
    pr_info("09_allocation: alloc_pages=%px pfn=%lu order=2 pages=%lu\n",
            pages, pfn, 1UL << 2);
    pr_info("09_allocation: kvmalloc=%px size=%u\n",
            kvmalloc_ptr, KVMALLOC_SIZE);

    return 0;
}

static void __exit allocation_compare_exit(void)
{
    if (kvmalloc_ptr) {
        kvfree(kvmalloc_ptr);
        kvmalloc_ptr = NULL;
    }

    if (pages) {
        __free_pages(pages, 2);
        pages = NULL;
    }

    if (vmalloc_ptr) {
        vfree(vmalloc_ptr);
        vmalloc_ptr = NULL;
    }

    if (kmalloc_ptr) {
        kfree(kmalloc_ptr);
        kmalloc_ptr = NULL;
    }

    pr_info("09_allocation: freed all allocations\n");
}

module_init(allocation_compare_init);
module_exit(allocation_compare_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational kmalloc/vmalloc/alloc_pages/kvmalloc comparison");
