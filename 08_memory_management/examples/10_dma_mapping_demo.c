/*
 * Educational platform-driver DMA/ioremap example.
 *
 * This driver is not a real hardware driver.
 * It demonstrates Linux DMA APIs and managed MMIO mapping.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/slab.h>
#include <linux/dma-mapping.h>

#define DMA_BUFFER_SIZE 4096

struct dma_demo_device {
    void __iomem *mmio;
    void *cpu_buffer;
    void *coherent_cpu;
    dma_addr_t coherent_dma;
    dma_addr_t streaming_dma;
    size_t streaming_size;
};

static int dma_demo_probe(struct platform_device *pdev)
{
    struct dma_demo_device *demo;
    struct resource *res;
    dma_addr_t map_addr;
    int ret;

    demo = devm_kzalloc(&pdev->dev, sizeof(*demo), GFP_KERNEL);
    if (!demo)
        return -ENOMEM;

    res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    if (res) {
        demo->mmio = devm_ioremap_resource(&pdev->dev, res);
        if (IS_ERR(demo->mmio))
            return PTR_ERR(demo->mmio);
    } else {
        dev_warn(&pdev->dev,
                 "no MMIO resource; ioremap demonstration disabled\n");
    }

    demo->coherent_cpu =
        dma_alloc_coherent(&pdev->dev,
                           DMA_BUFFER_SIZE,
                           &demo->coherent_dma,
                           GFP_KERNEL);
    if (!demo->coherent_cpu) {
        dev_err(&pdev->dev, "dma_alloc_coherent failed\n");
        return -ENOMEM;
    }

    demo->cpu_buffer = kmalloc(DMA_BUFFER_SIZE, GFP_KERNEL);
    if (!demo->cpu_buffer) {
        dma_free_coherent(&pdev->dev,
                          DMA_BUFFER_SIZE,
                          demo->coherent_cpu,
                          demo->coherent_dma);
        demo->coherent_cpu = NULL;
        return -ENOMEM;
    }

    demo->streaming_size = DMA_BUFFER_SIZE;
    map_addr = dma_map_single(&pdev->dev,
                              demo->cpu_buffer,
                              demo->streaming_size,
                              DMA_BIDIRECTIONAL);
    if (dma_mapping_error(&pdev->dev, map_addr)) {
        dev_err(&pdev->dev, "dma_map_single failed\n");
        kfree(demo->cpu_buffer);
        demo->cpu_buffer = NULL;
        dma_free_coherent(&pdev->dev,
                          DMA_BUFFER_SIZE,
                          demo->coherent_cpu,
                          demo->coherent_dma);
        demo->coherent_cpu = NULL;
        return -EIO;
    }

    demo->streaming_dma = map_addr;

    *((u8 *)demo->cpu_buffer) = 0x5A;
    dma_sync_single_for_device(&pdev->dev,
                               demo->streaming_dma,
                               demo->streaming_size,
                               DMA_BIDIRECTIONAL);

    dma_sync_single_for_cpu(&pdev->dev,
                            demo->streaming_dma,
                            demo->streaming_size,
                            DMA_FROM_DEVICE);

    dev_info(&pdev->dev,
             "coherent_cpu=%px coherent_dma=%pad "
             "streaming_dma=%pad\n",
             demo->coherent_cpu,
             &demo->coherent_dma,
             &demo->streaming_dma);

    platform_set_drvdata(pdev, demo);
    ret = 0;

    return ret;
}

static void dma_demo_remove(struct platform_device *pdev)
{
    struct dma_demo_device *demo = platform_get_drvdata(pdev);

    if (demo->streaming_dma) {
        dma_unmap_single(&pdev->dev,
                         demo->streaming_dma,
                         demo->streaming_size,
                         DMA_TO_DEVICE);
        demo->streaming_dma = 0;
    }

    if (demo->cpu_buffer) {
        kfree(demo->cpu_buffer);
        demo->cpu_buffer = NULL;
    }

    if (demo->coherent_cpu) {
        dma_free_coherent(&pdev->dev,
                          DMA_BUFFER_SIZE,
                          demo->coherent_cpu,
                          demo->coherent_dma);
        demo->coherent_cpu = NULL;
    }

    dev_info(&pdev->dev, "DMA demo removed\n");
}

static const struct of_device_id dma_demo_of_match[] = {
    { .compatible = "example,dma-mapping-demo" },
    { }
};
MODULE_DEVICE_TABLE(of, dma_demo_of_match);

static struct platform_driver dma_demo_driver = {
    .probe = dma_demo_probe,
    .remove = dma_demo_remove,
    .driver = {
        .name = "dma-mapping-demo",
        .of_match_table = dma_demo_of_match,
    },
};

module_platform_driver(dma_demo_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational ioremap and DMA mapping platform driver");
