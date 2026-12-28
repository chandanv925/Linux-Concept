Worked for 22s

Let's build a complete Linux kernel device driver to understand interrupts, specifically for an ARM-based Linux BSP system.

We will write an example platform driver for a hypothetical temperature sensor connected to the ARM SoC through an interrupt line.

The main objective is to understand how an interrupt travels from hardware to the Linux kernel, how the CPU executes the ISR, and how deferred work is performed.

We will cover:

* Hardware interrupt generation.

* ARM interrupt controller (GIC).

* Linux IRQ subsystem.

* Interrupt registration using `request_irq()`.

* Top half (hard IRQ handler).

* Bottom half.

* Tasklet.

* Workqueue.

* Threaded IRQ.

* Spinlocks and interrupt-safe critical sections.

* Interrupt disabling and enabling.

* Driver cleanup and resource management.

### 1\. First understand the architecture

Imagine this hardware setup:

![#gic | Austin Kim](https://images.openai.com/static-rsc-4/Ag7WkTeX4Ote17QwSE9QgVV-Yb4MkL7EcYOrBw4IQkthX18oLHTFstIB3XcHqbWHSOmJ70Df8oDvl2Kt6gJTwSK3zP24dx2sxbi4eecUgCFZFd4IHj8Dizj7yF7DgQXuPQtcMd1d0AuNN-nJd8u4kQi_yHsGGcbEvyEkHV6bUg876-hfo5NUkhJyeS_b0AN1?purpose=fullsize)

Our hypothetical temperature sensor has an interrupt output connected to an interrupt-capable GPIO of the ARM SoC.

The flow looks like this:

```text
       Temperature Sensor
              |
              | IRQ signal
              v
       ARM GPIO Controller
              |
              v
       ARM GIC Interrupt Controller
              |
              v
          ARM CPU
              |
              v
       Linux IRQ subsystem
              |
              v
       ISR (Top Half)
              |
       +------+------+
       |      |      |
       v      v      v
    Tasklet  Work   Threaded
             Queue    IRQ
       |      |      |
       +------+------+
              |
              v
       Deferred Processing
```

Important: The GIC is the interrupt controller in a typical ARM system. Linux uses the IRQ subsystem and IRQ domain mappings to connect hardware interrupt numbers to Linux virtual IRQ numbers.

### 2\. Our hypothetical hardware

Let's assume our temperature sensor has these registers:

| Register       | Offset | Purpose                    |
| -------------- | ------ | -------------------------- |
| SENSOR_STATUS  | 0x00   | Indicates interrupt status |
| SENSOR_TEMP    | 0x04   | Temperature value          |
| SENSOR_IRQ_EN  | 0x08   | Enables sensor interrupt   |
| SENSOR_IRQ_CLR | 0x0C   | Clears interrupt           |

Assumptions:

* Sensor communicates through memory-mapped registers.

* Sensor generates an interrupt when a new temperature reading is available.

* Interrupt is connected to the ARM GIC through a GPIO interrupt controller.

* Device Tree describes the hardware.

* Linux platform driver handles the device.

These are illustrative registers, not registers from a real sensor.

### 3\. Complete Linux platform driver

We will implement all three interrupt-processing mechanisms in the same example:

* Hard IRQ: Executes immediately when the interrupt arrives.

* Tasklet: Performs short deferred processing in softirq context.

* Workqueue: Performs longer deferred processing in process context.

We will also look at threaded IRQ as an alternative.

### File: `arm_temp_irq_driver.c`

```c

/*
 * ============================================================
 * ARM LINUX TEMPERATURE SENSOR - INTERRUPT DEMONSTRATION
 * ============================================================
 *
 * Demonstrates:
 *
 * 1. Platform driver
 * 2. Memory mapped I/O
 * 3. IRQ registration
 * 4. Top half / Hard IRQ handler
 * 5. Bottom half using tasklet
 * 6. Bottom half using workqueue
 * 7. Spinlock
 * 8. Interrupt synchronization
 * 9. Driver cleanup
 *
 * This is an educational example.
 * Register offsets and interrupt behavior are hypothetical.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/delay.h>

/* ============================================================
 * 1. HARDWARE REGISTER DEFINITIONS
 * ============================================================
 */

#define SENSOR_STATUS      0x00
#define SENSOR_TEMP        0x04
#define SENSOR_IRQ_EN      0x08
#define SENSOR_IRQ_CLR     0x0C

/*
 * Our hypothetical sensor:
 *
 * STATUS = 1 means data is ready.
 * TEMP   = temperature reading.
 * IRQ_EN = 1 enables sensor interrupt.
 * IRQ_CLR = write 1 to clear interrupt.
 */

/* ============================================================
 * 2. DRIVER PRIVATE DATA
 * ============================================================
 */

struct arm_temp_device {

    /* Base address of sensor registers */
    void __iomem *base;

    /* Linux virtual IRQ number */
    int irq;

    /* Deferred processing mechanisms */
    struct tasklet_struct tasklet;
    struct work_struct work;

    /*
     * Protect shared data between interrupt
     * context and deferred execution contexts.
     */
    spinlock_t lock;

    /* Latest temperature reading */
    int temperature;

    /* Number of received interrupts */
    unsigned int irq_count;
};

/* ============================================================
 * 3. TASKLET CALLBACK - BOTTOM HALF
 * ============================================================
 *
 * Execution context:
 * Softirq context.
 *
 * Cannot:
 * - Sleep
 * - Call mutex_lock()
 * - Perform blocking operations
 *
 * Can:
 * - Access hardware carefully
 * - Use spinlocks
 * - Perform short processing
 */

static void sensor_tasklet_handler(struct tasklet_struct *t)
{
    struct arm_temp_device *sensor =
        from_tasklet(sensor, t, tasklet);

    unsigned long flags;
    int temp;

    /*
     * Obtain shared data.
     *
     * ISR may update this data.
     * Protect access using spinlock.
     */
    spin_lock_irqsave(&sensor->lock, flags);

    temp = sensor->temperature;

    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("TASKLET: Processing temperature = %d\n", temp);

    /*
     * Keep tasklet processing short.
     * Never use msleep() here.
     */

}

/* ============================================================
 * 4. WORKQUEUE CALLBACK - BOTTOM HALF
 * ============================================================
 *
 * Execution context:
 * Process context (kernel worker thread).
 *
 * Can:
 * - Sleep
 * - Use mutexes
 * - Perform lengthy processing
 * - Communicate with other subsystems
 */

static void sensor_work_handler(struct work_struct *work)
{
    struct arm_temp_device *sensor =
        container_of(work,
                     struct arm_temp_device,
                     work);

    unsigned long flags;
    int temp;

    spin_lock_irqsave(&sensor->lock, flags);

    temp = sensor->temperature;

    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("WORKQUEUE: Processing temperature = %d\n", temp);

    /*
     * Workqueue executes in process context.
     *
     * Sleep is allowed here.
     *
     * Example: simulate a lengthy operation.
     */
    msleep(100);

    pr_info("WORKQUEUE: Processing completed\n");
}

/* ============================================================
 * 5. TOP HALF - HARD IRQ HANDLER
 * ============================================================
 *
 * This function executes when the ARM CPU receives
 * an interrupt routed through the GIC and Linux IRQ subsystem.
 *
 * Execution context:
 * Hard IRQ context.
 *
 * Important:
 * - Do not sleep.
 * - Do not use mutexes.
 * - Keep execution short.
 * - Acknowledge the device interrupt.
 * - Schedule deferred processing.
 */

static irqreturn_t sensor_irq_handler(int irq, void *dev_id)
{
    struct arm_temp_device *sensor = dev_id;

    unsigned long flags;

    u32 status;
    int temp;

    /*
     * STEP 1:
     * Check whether our device generated the interrupt.
     *
     * This is particularly important for shared IRQ lines.
     */
    status = readl(sensor->base + SENSOR_STATUS);

    if (!(status & 0x1))
        return IRQ_NONE;

    /*
     * STEP 2:
     * Read temperature from hardware.
     *
     * MMIO read is performed using readl().
     */
    temp = readl(sensor->base + SENSOR_TEMP);

    /*
     * STEP 3:
     * Acknowledge/clear the device interrupt.
     *
     * This register's write-one-to-clear behavior
     * is an assumption for this example.
     */
    writel(0x1, sensor->base + SENSOR_IRQ_CLR);

    /*
     * STEP 4:
     * Update shared driver data.
     *
     * The lock protects data shared with tasklet
     * and workqueue callbacks.
     */
    spin_lock_irqsave(&sensor->lock, flags);

    sensor->temperature = temp;
    sensor->irq_count++;

    spin_unlock_irqrestore(&sensor->lock, flags);

    pr_info("HARD IRQ: Interrupt received, temp = %d\n",
            temp);

    /*
     * STEP 5:
     * Schedule tasklet.
     *
     * Tasklet will execute later in softirq context.
     *
     * It does NOT execute immediately here.
     */
    tasklet_schedule(&sensor->tasklet);

    /*
     * STEP 6:
     * Schedule workqueue.
     *
     * Work will execute later in a kernel worker thread.
     *
     * It does NOT execute immediately here.
     */
    schedule_work(&sensor->work);

    /*
     * STEP 7:
     * Inform Linux that this interrupt was handled.
     */
    return IRQ_HANDLED;
}

/* ============================================================
 * 6. PLATFORM DRIVER PROBE
 * ============================================================
 *
 * Probe is called when Linux matches:
 *
 * Device Tree compatible string
 *             |
 *             v
 * Platform device
 *             |
 *             v
 * Platform driver
 *
 * This function initializes our driver.
 */

static int arm_temp_probe(struct platform_device *pdev)
{
    struct arm_temp_device *sensor;

    struct resource *res;

    int ret;

    pr_info("TEMP DRIVER: Probe started\n");

    /*
     * STEP 1:
     * Allocate private driver memory.
     */
    sensor = devm_kzalloc(&pdev->dev,
                          sizeof(*sensor),
                          GFP_KERNEL);

    if (!sensor)
        return -ENOMEM;

    /*
     * STEP 2:
     * Get memory resource from Device Tree.
     */
    res = platform_get_resource(pdev,
                                IORESOURCE_MEM,
                                0);

    /*
     * STEP 3:
     * Map physical register addresses into
     * kernel virtual address space.
     */
    sensor->base = devm_ioremap_resource(&pdev->dev, res);

    if (IS_ERR(sensor->base))
        return PTR_ERR(sensor->base);

    /*
     * STEP 4:
     * Get Linux IRQ number.
     *
     * Device Tree interrupt information is translated
     * through the IRQ domain into a Linux virtual IRQ.
     */
    sensor->irq = platform_get_irq(pdev, 0);

    if (sensor->irq < 0)
        return sensor->irq;

    /*
     * STEP 5:
     * Initialize spinlock.
     */
    spin_lock_init(&sensor->lock);

    /*
     * STEP 6:
     * Initialize tasklet.
     */
    tasklet_setup(&sensor->tasklet,
                  sensor_tasklet_handler);

    /*
     * STEP 7:
     * Initialize workqueue work item.
     *
     * schedule_work() uses the kernel's system workqueue.
     */
    INIT_WORK(&sensor->work,
              sensor_work_handler);

    /*
     * STEP 8:
     * Save private data in platform device.
     */
    platform_set_drvdata(pdev, sensor);

    /*
     * STEP 9:
     * Request IRQ from Linux.
     *
     * Linux registers our ISR against this IRQ.
     *
     * IRQF_TRIGGER_RISING:
     * Interrupt is triggered on rising edge.
     *
     * Trigger configuration should agree with
     * the actual hardware and Device Tree.
     */
    ret = devm_request_irq(&pdev->dev,
                           sensor->irq,
                           sensor_irq_handler,
                           IRQF_TRIGGER_RISING,
                           "arm_temp_irq",
                           sensor);

    if (ret) {

        tasklet_kill(&sensor->tasklet);

        cancel_work_sync(&sensor->work);

        dev_err(&pdev->dev,
                "Failed to request IRQ\n");

        return ret;
    }

    /*
     * STEP 10:
     * Enable sensor interrupt generation.
     *
     * Do this after the IRQ handler is registered.
     */
    writel(0x1, sensor->base + SENSOR_IRQ_EN);

    pr_info("TEMP DRIVER: Probe completed\n");

    return 0;
}

/* ============================================================
 * 7. PLATFORM DRIVER REMOVE
 * ============================================================
 *
 * Called when device is removed or driver is unloaded.
 *
 * We must stop new interrupt activity and make sure
 * deferred callbacks have completed before freeing memory.
 */

static void arm_temp_remove(struct platform_device *pdev)
{
    struct arm_temp_device *sensor =
        platform_get_drvdata(pdev);

    pr_info("TEMP DRIVER: Remove started\n");

    /*
     * STEP 1:
     * Disable interrupt generation inside the sensor.
     */
    writel(0x0, sensor->base + SENSOR_IRQ_EN);

    /*
     * STEP 2:
     * Disable Linux IRQ and wait for active handler.
     *
     * devm_request_irq() will release the IRQ automatically
     * when the driver is removed.
     */
    disable_irq(sensor->irq);

    /*
     * STEP 3:
     * Stop any pending tasklet.
     */
    tasklet_kill(&sensor->tasklet);

    /*
     * STEP 4:
     * Wait for pending/running work to finish.
     */
    cancel_work_sync(&sensor->work);

    /*
     * STEP 5:
     * Re-enable the IRQ before returning.
     *
     * This balances disable_irq(); devres will then
     * release the requested IRQ during device removal.
     */
    enable_irq(sensor->irq);

    pr_info("TEMP DRIVER: Remove completed\n");
}

/* ============================================================
 * 8. DEVICE TREE MATCH TABLE
 * ============================================================
 */

static const struct of_device_id arm_temp_of_match[] = {

    {
        .compatible = "example,arm-temp-sensor"
    },

    { }
};

MODULE_DEVICE_TABLE(of, arm_temp_of_match);

/* ============================================================
 * 9. PLATFORM DRIVER STRUCTURE
 * ============================================================
 */

static struct platform_driver arm_temp_driver = {

    .probe  = arm_temp_probe,

    .remove = arm_temp_remove,

    .driver = {

        .name = "arm-temp-driver",

        .of_match_table = arm_temp_of_match,
    },
};

/* ============================================================
 * 10. MODULE REGISTRATION
 * ============================================================
 */

module_platform_driver(arm_temp_driver);

MODULE_LICENSE("GPL");

MODULE_AUTHOR("Linux BSP Learning");

MODULE_DESCRIPTION(
    "ARM Linux interrupt handling demonstration"
);
```

A note about the example: This demonstrates the mechanisms together for learning. Tasklet and workqueue both receive the same latest temperature sample, so repeated interrupts can overwrite intermediate samples and work items can be coalesced. A production sensor driver should use a FIFO, ring buffer, or another suitable mechanism if every sample must be preserved. Also, real hardware needs its actual register semantics and interrupt-trigger configuration.

### 4\. Understanding the top half: What happens when an interrupt arrives?

Let's trace the actual execution.

Suppose the temperature sensor detects a new reading.

![Linux Interrupt Flow: Hardware to ISR | Gopal Chakraborty posted on the topic | LinkedIn](https://images.openai.com/static-rsc-4/VgERVPBPUKcABJjPrkAroJBEn6omUN65RUKgKFouJYoO0En3bejsVsf7Mmq6hNGvgVSYwNgI4kQ-dC-6MJccnnWDx_Y2P2VdTqayTj595iT_DZkgks_A8rqzpoAEDBTW_ltif3L7MezAjoxHbE33feD0A3xiKaucBFIY04OiKJJV-iNN6Fqbn5_IIwKiYR6Z?purpose=fullsize)

The sequence is:

* Sensor asserts its IRQ signal.

* GPIO interrupt controller detects the signal.

* GIC receives the interrupt.

* GIC signals the ARM CPU.

* ARM CPU enters its exception/IRQ handling path.

* Linux interrupt entry code executes.

* Linux IRQ subsystem identifies the corresponding registered handler.

* Our `sensor_irq_handler()` executes.

Now look at the most important function:

```c
static irqreturn_t sensor_irq_handler(int irq, void *dev_id)
```

### What are these two arguments?

`irq`

This is the Linux virtual IRQ number, not necessarily the physical interrupt number used by the GIC.

`dev_id`

This is the private data pointer that we supplied while registering the interrupt:

```c
devm_request_irq(&pdev->dev,
                 sensor->irq,
                 sensor_irq_handler,
                 IRQF_TRIGGER_RISING,
                 "arm_temp_irq",
                 sensor);
```

Therefore:

```c
struct arm_temp_device *sensor = dev_id;
```

gives us access to the driver's private data.

### Why do we return IRQ_HANDLED?

Linux needs to know whether our driver handled the interrupt.

| Return value    | Meaning                                    |
| --------------- | ------------------------------------------ |
| IRQ_HANDLED     | Our driver handled the interrupt           |
| IRQ_NONE        | This device did not generate the interrupt |
| IRQ_WAKE_THREAD | Wake the threaded IRQ handler              |

For shared interrupts, checking the device's status register is particularly important.

### 5\. Understanding bottom halves

The hard IRQ handler should finish quickly.

Imagine the sensor interrupt requires:

* Reading a register.

* Acknowledging the interrupt.

* Updating shared data.

* Processing a large amount of data.

* Sending information to another subsystem.

Doing everything inside the hard IRQ handler is not a good design.

Linux provides deferred execution mechanisms.

Hard IRQ context

Cannot sleep

* Immediate interrupt handling.

* Acknowledge hardware.

* Capture necessary data.

* Schedule deferred processing.

Tasklet / Softirq context

Cannot sleep

* Short deferred operations.

* Runs in softirq context.

* Uses spinlocks when needed.

Workqueue / Process context

Can sleep

* Longer operations.

* Mutexes are allowed.

* Can use sleeping APIs.

### A. Tasklet

In our driver:

```c
tasklet_schedule(&sensor->tasklet);
```

This schedules the tasklet.

It does not immediately execute the tasklet function.

Later, Linux executes:

```c
sensor_tasklet_handler()
```

The important point is that a tasklet is executed in softirq context, not in the context of a normal user process.

Tasklets are serialized against concurrent execution of the same tasklet, but different tasklets can run concurrently on different CPUs.

BSP engineering note: Tasklets are a legacy mechanism and are deprecated in newer Linux kernel development. You should understand them because existing drivers use them, but for new drivers, threaded IRQs and workqueues are often preferable.

### B. Workqueue

In our driver:

```c
schedule_work(&sensor->work);
```

This schedules a work item.

Later, a kernel worker thread executes:

```c
sensor_work_handler()
```

Unlike a tasklet, a workqueue callback runs in process context.

For example:

```c
static void sensor_work_handler(struct work_struct *work)
{
    msleep(100);

    pr_info("Work completed\n");
}
```

This is allowed because the callback runs in process context.

But the same `msleep()` inside the hard IRQ handler or tasklet is invalid.

### C. Threaded IRQ

There is another very important mechanism that you should learn as a Linux BSP engineer.

Instead of explicitly scheduling a tasklet or workqueue, Linux can create a threaded interrupt handler.

It has two parts:

* Primary handler: executes in hard IRQ context.

* Thread function: executes in process context.

Here is an alternative implementation.

```c
/* Primary handler: HARD IRQ CONTEXT */

static irqreturn_t senso