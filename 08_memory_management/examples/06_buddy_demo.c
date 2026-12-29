/*
 * Educational buddy allocator module.
 *
 * Usage:
 *   sudo insmod 06_buddy_demo.ko order=2 count=2
 *   cat /proc/buddyinfo
 *   sudo rmmod 06_buddy_demo
 *
 * This module holds allocated pages until unload.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/gfp.h>
#include <linux/mm.h>
#include <linux/page-flags.h>

#define MAX_HELD_PAGES 32

static int order;
module_param(order, int, 0444);
MODULE_PARM_DESC(order, "Buddy order; order n allocates 2^n pages");

static int count = 1;
module_param(count, int, 0444);
MODULE_PARM_DESC(count, "Number of allocations to hold");

static struct page *held_pages[MAX_HELD_PAGES];
static int held_count;

static int __init buddy_demo_init(void)
{
    int i;

    if (order < 0 || order >= MAX_ORDER) {
        pr_err("buddy_demo: order must be 0..%d\n", MAX_ORDER - 1);
        return -EINVAL;
    }

    if (count < 1 || count > MAX_HELD_PAGES) {
        pr_err("buddy_demo: count must be 1..%d\n", MAX_HELD_PAGES);
        return -EINVAL;
    }

    for (i = 0; i < count; i++) {
        struct page *page =
            alloc_pages(GFP_KERNEL | __GFP_COMP, order);

        if (!page) {
            pr_err("buddy_demo: allocation %d failed\n", i);
            goto free_held;
        }

        held_pages[held_count++] = page;

        pr_info("buddy_demo: allocation=%d order=%d pages=%lu pfn=%lu "
                "page=%px\n",
                i, order, (unsigned long)(1UL << order),
                (unsigned long)page_to_pfn(page), page);
    }

    pr_info("buddy_demo: held %d allocation(s), order=%d\n",
            held_count, order);
    return 0;

free_held:
    while (held_count > 0) {
        held_count--;
        __free_pages(held_pages[held_count], order);
        held_pages[held_count] = NULL;
    }

    return -ENOMEM;
}

static void __exit buddy_demo_exit(void)
{
    while (held_count > 0) {
        held_count--;
        __free_pages(held_pages[held_count], order);
        held_pages[held_count] = NULL;
    }

    pr_info("buddy_demo: freed held allocations\n");
}

module_init(buddy_demo_init);
module_exit(buddy_demo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational buddy allocator alloc_pages demo");
