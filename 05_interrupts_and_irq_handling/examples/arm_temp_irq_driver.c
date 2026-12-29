/*
 * Educational ARM platform-driver interrupt example.
 *
 * Hypothetical memory-mapped temperature sensor:
 * - STATUS  0x00
 * - TEMP    0x04
 * - IRQ_EN  0x08
 * - IRQ_CLR 0x0C
 *
 * This example demonstrates:
 * - platform probe
 * - Device Tree IRQ lookup
 * - devm_request_irq()
 * - hard IRQ top half
 * - tasklet bottom half
 * - workqueue bottom half
 * - spinlock synchronization
 * - remove/cleanup sequence
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/delay.h>

#define SENSOR_STATUS      0x00
#define SENSOR_TEMP        0x04
#define SENSOR_IRQ_EN      0x08
#define SENSOR_IRQ_CLR     0x0C

struct arm_temp_device {
    void __iomem *base;
    int irq;
    struct tasklet_struct tasklet;
    struct work_struct work;
    spinlock_t lock;
    int temperature;
    unsigned int irq_count;
};

static void sensor_tasklet_handler(struct tasklet_struct *t)
{
    struct arm_temp_device *sensor =
        from_tasklet(sensor, t, tasklet);
    unsigned long flags;
    int temperature;

    spin_lock_irqsave(&sensor->lock, flags);
    temperature = sensor->temperature;
    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("arm_temp: tasklet temperature=%d\n", temperature);
}

static void sensor_work_handler(struct work_struct *work)
{
    struct arm_temp_device *sensor =
        container_of(work, struct arm_temp_device, work);
    unsigned long flags;
    int temperature;

    spin_lock_irqsave(&sensor->lock, flags);
    temperature = sensor->temperature;
    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("arm_temp: workqueue temperature=%d\n", temperature);

    /* Allowed because workqueue callbacks run in process context. */
    msleep(100);

    pr_info("arm_temp: workqueue completed\n");
}

static irqreturn_t sensor_irq_handler(int irq, void *dev_id)
{
    struct arm_temp_device *sensor = dev_id;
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

    pr_info("arm_temp: hard IRQ temperature=%d\n", temperature);

    tasklet_schedule(&sensor->tasklet);
    schedule_work(&sensor->work);

    return IRQ_HANDLED;
}

static int arm_temp_probe(struct platform_device *pdev)
{
    struct arm_temp_device *sensor;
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
    tasklet_setup(&sensor->tasklet, sensor_tasklet_handler);
    INIT_WORK(&sensor->work, sensor_work_handler);
    platform_set_drvdata(pdev, sensor);

    ret = devm_request_irq(&pdev->dev,
                           sensor->irq,
                           sensor_irq_handler,
                           IRQF_TRIGGER_RISING,
                           "arm_temp_irq",
                           sensor);
    if (ret) {
        tasklet_kill(&sensor->tasklet);
        cancel_work_sync(&sensor->work);
        dev_err(&pdev->dev, "request_irq failed: %d\n", ret);
        return ret;
    }

    writel(0x1, sensor->base + SENSOR_IRQ_EN);
    dev_info(&pdev->dev, "probe complete; IRQ=%d\n", sensor->irq);

    return 0;
}

static void arm_temp_remove(struct platform_device *pdev)
{
    struct arm_temp_device *sensor = platform_get_drvdata(pdev);

    writel(0x0, sensor->base + SENSOR_IRQ_EN);
    disable_irq(sensor->irq);
    tasklet_kill(&sensor->tasklet);
    cancel_work_sync(&sensor->work);
    enable_irq(sensor->irq);

    dev_info(&pdev->dev, "remove complete\n");
}

static const struct of_device_id arm_temp_of_match[] = {
    { .compatible = "example,arm-temp-sensor" },
    { }
};
MODULE_DEVICE_TABLE(of, arm_temp_of_match);

static struct platform_driver arm_temp_driver = {
    .probe = arm_temp_probe,
    .remove = arm_temp_remove,
    .driver = {
        .name = "arm-temp-hard-tasklet-work",
        .of_match_table = arm_temp_of_match,
    },
};

module_platform_driver(arm_temp_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Linux-Consept");
MODULE_DESCRIPTION("Educational hard IRQ, tasklet, and workqueue platform driver");
