/*
 * Educational threaded-IRQ platform driver.
 *
 * Primary handler: hard IRQ context.
 * Thread handler: process/kernel-thread context.
 *
 * The primary handler verifies and clears the device interrupt.
 * It returns IRQ_WAKE_THREAD. The kernel wakes the threaded handler.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
#include <linux/delay.h>

#define SENSOR_STATUS      0x00
#define SENSOR_TEMP        0x04
#define SENSOR_IRQ_EN      0x08
#define SENSOR_IRQ_CLR     0x0C

struct arm_temp_threaded_device {
    void __iomem *base;
    int irq;
    spinlock_t lock;
    int temperature;
    unsigned int irq_count;
};

static irqreturn_t sensor_primary_irq_handler(int irq, void *dev_id)
{
    struct arm_temp_threaded_device *sensor = dev_id;
    unsigned long flags;
    u32 status;
    int temperature;

    (void)irq;

    status = readl(sensor->base + SENSOR_STATUS);
    if (!(status & 0x1))
        return IRQ_NONE;

    temperature = readl(sensor->base + SENSOR_TEMP);
    writel(0x1, sensor->base + SENSOR_IRQ_CLR);

    spin_lock_irqsave(&sensor->lock, flags);
    sensor->temperature = temperature;
    sensor->irq_count++;
    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("arm_temp_threaded: primary hard IRQ temperature=%d\n",
            temperature);

    return IRQ_WAKE_THREAD;
}

static irqreturn_t sensor_threaded_irq_handler(int irq, void *dev_id)
{
    struct arm_temp_threaded_device *sensor = dev_id;
    unsigned long flags;
    int temperature;

    (void)irq;

    spin_lock_irqsave(&sensor->lock, flags);
    temperature = sensor->temperature;
    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("arm_temp_threaded: thread started temperature=%d\n",
            temperature);

    /* Allowed: threaded IRQ handlers run in process context. */
    msleep(100);

    pr_info("arm_temp_threaded: thread completed\n");

    return IRQ_HANDLED;
}

static int arm_temp_threaded_probe(struct platform_device *pdev)
{
    struct arm_temp_threaded_device *sensor;
    int ret;

    sensor = devm_kzalloc(&pdev->dev, sizeof(*sensor), GFP_KERNEL);
    if (!sensor)
        return -ENOMEM;

    sensor->base = devm_platform_ioremap_resource(pdev, 0);
    if (IS_ERR(sensor->base))
        return PTR_ERR(sensor->base);

    sensor->irq = platform_get_irq(pdev, 0);
    if (sensor->irq < 0)
        return sensor->irq;

    spin_lock_init(&sensor->lock);
    platform_set_drvdata(pdev, sensor);

    ret = devm_request_threaded_irq(&pdev->dev,
                                    sensor->irq,
                                    sensor_primary_irq_handler,
                                    sensor_threaded_irq_handler,
                                    IRQF_ONESHOT | IRQF_TRIGGER_RISING,
                                    "arm_temp_threaded",
                                    sensor);
    if (ret) {
        dev_err(&pdev->dev,
                "request_threaded_irq failed: %d\n", ret);
        return ret;
    }

    writel(0x1, sensor->base + SENSOR_IRQ_EN);
    dev_info(&pdev->dev,
             "threaded probe complete; IRQ=%d\n", sensor->irq);

    return 0;
}

static void arm_temp_threaded_remove(struct platform_device *pdev)
{
    struct arm_temp_threaded_device *sensor =
        platform_get_drvdata(pdev);

    writel(0x0, sensor->base + SENSOR_IRQ_EN);
    disable_irq(sensor->irq);
    enable_irq(sensor->irq);

    dev_info(&pdev->dev, "threaded remove complete\n");
}

static const struct of_device_id arm_temp_threaded_of_match[] = {
    { .compatible = "example,arm-temp-sensor" },
    { }
};
MODULE_DEVICE_TABLE(of, arm_temp_threaded_of_match);

static struct platform_driver arm_temp_threaded_driver = {
    .probe = arm_temp_threaded_probe,
    .remove = arm_temp_threaded_remove,
    .driver = {
        .name = "arm-temp-threaded",
        .of_match_table = arm_temp_threaded_of_match,
    },
};

module_platform_driver(arm_temp_threaded_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational primary and threaded IRQ platform driver");
