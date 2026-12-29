/*
 * Educational SLUB/kmem_cache/kmalloc module.
 *
 * Usage:
 *   sudo insmod 08_kmalloc_cache.ko
 *   dmesg | tail
 *   cat /proc/slabinfo
 *   sudo rmmod 08_kmalloc_cache
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>

struct demo_object {
    u64 sequence;
    u8 payload[120];
};

static struct kmem_cache *demo_cache;
static struct demo_object *cached_object;
static void *kmalloc_buffer;

static int __init kmalloc_cache_init(void)
{
    demo_cache = kmem_cache_create("linux_concept_demo",
                                   sizeof(struct demo_object),
                                   0,
                                   SLAB_HWCACHE_ALIGN,
                                   NULL);
    if (!demo_cache) {
        pr_err("08_kmalloc_cache: kmem_cache_create failed\n");
        return -ENOMEM;
    }

    cached_object = kmem_cache_alloc(demo_cache, GFP_KERNEL);
    if (!cached_object) {
        pr_err("08_kmalloc_cache: kmem_cache_alloc failed\n");
        kmem_cache_destroy(demo_cache);
        demo_cache = NULL;
        return -ENOMEM;
    }

    cached_object->sequence = 1;
    cached_object->payload[0] = 0x5A;

    kmalloc_buffer = kmalloc(64, GFP_KERNEL);
    if (!kmalloc_buffer) {
        pr_err("08_kmalloc_cache: kmalloc failed\n");
        kmem_cache_free(demo_cache, cached_object);
        cached_object = NULL;
        kmem_cache_destroy(demo_cache);
        demo_cache = NULL;
        return -ENOMEM;
    }

    *((u8 *)kmalloc_buffer) = 0xA5;

    pr_info("08_kmalloc_cache: cache=%px object=%px "
            "kmalloc=%px object_size=%zu\n",
            demo_cache, cached_object, kmalloc_buffer,
            sizeof(struct demo_object));

    return 0;
}

static void __exit kmalloc_cache_exit(void)
{
    if (kmalloc_buffer) {
        kfree(kmalloc_buffer);
        kmalloc_buffer = NULL;
    }

    if (cached_object) {
        kmem_cache_free(demo_cache, cached_object);
        cached_object = NULL;
    }

    if (demo_cache) {
        kmem_cache_destroy(demo_cache);
        demo_cache = NULL;
    }

    pr_info("08_kmalloc_cache: freed allocations and cache\n");
}

module_init(kmalloc_cache_init);
module_exit(kmalloc_cache_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational kmem_cache and kmalloc module");
