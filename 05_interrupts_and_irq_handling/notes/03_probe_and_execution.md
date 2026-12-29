# Platform Probe, IRQ Request, and Execution Flow

This note merges the platform-driver probe example with the interrupt
execution model. The hardware is hypothetical: a memory-mapped temperature
sensor connected through a GPIO interrupt controller to an ARM GIC.

## Hypothetical Hardware

| Register | Offset | Purpose |
|---|---:|---|
| `SENSOR_STATUS` | `0x00` | Interrupt status |
| `SENSOR_TEMP` | `0x04` | Latest temperature |
| `SENSOR_IRQ_EN` | `0x08` | Enable interrupt generation |
| `SENSOR_IRQ_CLR` | `0x0C` | Clear interrupt |

Assumptions:

- Registers are memory-mapped.
- A new reading raises an interrupt.
- The GPIO controller routes the line to the GIC.
- Device Tree describes the hardware.
- A platform driver binds to the device.
- The register behavior shown here is educational, not a real sensor ABI.

## Hardware to Driver Flow

```text
Sensor
  -> sensor IRQ output
  -> GPIO interrupt controller
  -> GIC
  -> ARM CPU IRQ exception
  -> architecture interrupt entry
  -> generic IRQ dispatch
  -> irq_desc / irqaction
  -> platform driver's ISR
  -> tasklet/workqueue/threaded IRQ
  -> deferred processing
```

The Linux IRQ number from `platform_get_irq()` is a Linux virtual IRQ. It is
not necessarily the physical GIC SPI/PPI number or GPIO controller line.
The IRQ domain translates the hardware interrupt specification into the Linux
IRQ number.

## Probe Sequence

The platform driver's `probe()` should:

1. Allocate private data.
2. Obtain the memory resource.
3. Map registers with `devm_platform_ioremap_resource()`.
4. Obtain the Linux IRQ with `platform_get_irq()`.
5. Initialize locks and deferred work.
6. Save private data.
7. Register the IRQ handler.
8. Enable hardware interrupt generation.

The IRQ handler must be registered before hardware interrupt generation is
enabled. Otherwise the device can assert an interrupt with no handler.

## `request_irq()` in Probe

The platform example uses `devm_request_irq()` in probe:

```c
ret = devm_request_irq(&pdev->dev,
                       sensor->irq,
                       sensor_irq_handler,
                       IRQF_TRIGGER_RISING,
                       "arm_temp_irq",
                       sensor);
```

Arguments:

| Argument | Meaning |
|---|---|
| `&pdev->dev` | Device for devres cleanup |
| `sensor->irq` | Linux virtual IRQ number |
| `sensor_irq_handler` | Hard IRQ handler |
| `IRQF_TRIGGER_RISING` | Requested trigger configuration |
| `"arm_temp_irq"` | Handler name shown in `/proc/interrupts` |
| `sensor` | `dev_id` passed to the handler |

The `dev_id` pointer is not automatically a device structure. It is exactly the
pointer supplied by the driver. The handler uses it to recover private data:

```c
struct arm_temp_device *sensor = dev_id;
```

For a shared IRQ, `dev_id` must be unique and the handler must verify that its
own device generated the interrupt.

## Hard IRQ Handler

The hard IRQ handler runs in hard IRQ context:

```c
static irqreturn_t sensor_irq_handler(int irq, void *dev_id)
{
    struct arm_temp_device *sensor = dev_id;
    u32 status;

    status = readl(sensor->base + SENSOR_STATUS);
    if (!(status & 0x1))
        return IRQ_NONE;

    writel(0x1, sensor->base + SENSOR_IRQ_CLR);
    return IRQ_HANDLED;
}
```

The complete example reads the temperature, updates shared state, and schedules
tasklet/workqueue callbacks.

The top half should:

- Check ownership.
- Read the minimum required status.
- Acknowledge or clear the hardware interrupt.
- Capture required data.
- Update atomic or lock-protected state.
- Schedule deferred work.
- Return `IRQ_HANDLED`, `IRQ_NONE`, or `IRQ_WAKE_THREAD`.

It should not:

- Sleep.
- Acquire a mutex.
- Use `msleep()`.
- Perform blocking allocation.
- Perform filesystem/network I/O.
- Run long computations.
- Print repeatedly.

## Return Values

| Return | Meaning |
|---|---|
| `IRQ_HANDLED` | This handler recognized and handled the interrupt |
| `IRQ_NONE` | This handler did not recognize the interrupt |
| `IRQ_WAKE_THREAD` | Wake a threaded IRQ handler |

For a shared IRQ, `IRQ_NONE` is important. If the handler claims an interrupt
that it did not own, other handlers on the same IRQ may never see it.

## Tasklet Bottom Half

The complete example schedules:

```c
tasklet_schedule(&sensor->tasklet);
```

Later, Linux runs `sensor_tasklet_handler()` in softirq context.

Tasklet properties:

- Cannot sleep.
- Uses spinlocks for shared data.
- Serialized against concurrent execution of the same tasklet.
- Different tasklets can run concurrently on different CPUs.
- Suitable for short deferred work.
- Tasklet is a legacy API for existing drivers.

Tasklet is softirq-based. It is not a separate user process or kernel thread.

## Workqueue Bottom Half

The complete example schedules:

```c
schedule_work(&sensor->work);
```

Later, a kernel worker thread executes `sensor_work_handler()`.

Workqueue properties:

- Runs in process context.
- May sleep.
- May use mutexes.
- May perform blocking I/O.
- Can be delayed by scheduling.
- Uses the system workqueue unless a dedicated workqueue is created.

The example uses `msleep(100)` to demonstrate that sleeping is allowed in
workqueue context. The same call is invalid in hard IRQ or tasklet context.

## Threaded IRQ Alternative

Threaded IRQ is a second registration model:

```text
primary handler
  -> hard IRQ context
  -> verify/clear hardware
  -> return IRQ_WAKE_THREAD
  -> kernel wakes thread
       -> threaded handler
          -> process context
          -> may sleep
```

The complete alternative uses:

```c
devm_request_threaded_irq(&pdev->dev,
                          sensor->irq,
                          sensor_primary_irq_handler,
                          sensor_threaded_irq_handler,
                          IRQF_ONESHOT | IRQF_TRIGGER_RISING,
                          "arm_temp_threaded",
                          sensor);
```

`IRQF_ONESHOT` is important when the primary handler returns
`IRQ_WAKE_THREAD`. It keeps the IRQ line masked until the threaded handler
finishes.

The primary handler should:

- Check ownership.
- Clear or acknowledge the device.
- Capture minimum data.
- Return `IRQ_WAKE_THREAD`.

The threaded handler should:

- Perform the longer processing.
- Read or process the captured sample.
- Sleep if required.
- Use mutexes if required.
- Return `IRQ_HANDLED`.

Threaded IRQ is often preferable for slow device work because it avoids
explicit tasklet/workqueue scheduling.

## Direct Softirq

Direct softirq registration is a core/kernel-internal mechanism:

```c
open_softirq(SOME_SOFTIRQ, handler);
raise_softirq(SOME_SOFTIRQ);
```

Normal loadable device drivers should not register a new softirq type. The
`open_softirq()` API is for core subsystems with an assigned softirq slot.
Tasklet is the normal driver-facing softirq-based deferred mechanism.

Therefore the normal driver-facing choices are:

| Mechanism | Context | Sleep | Typical use |
|---|---|---|---|
| Hard IRQ | Hard IRQ | No | Minimal acknowledgement and capture |
| Tasklet | Softirq | No | Short serialized deferred work |
| Workqueue | Kernel worker/process | Yes | Longer/blocking work |
| Threaded IRQ | Kernel thread/process | Yes | Slow interrupt-driven device work |

## Shared Data and Locking

The example uses a spinlock because hard IRQ context and deferred callbacks
share `temperature` and `irq_count`.

The hard IRQ handler uses `spin_lock_irqsave()` because it can run while
process-context code is holding the same lock.

The tasklet uses `spin_lock_irqsave()` because it can run concurrently with
the hard IRQ handler.

The workqueue uses `spin_lock_irqsave()` because it can run concurrently with
the hard IRQ handler.

The threaded handler can use `spin_lock_irqsave()` if the hard IRQ handler
updates shared data. It could use a mutex only if the hard IRQ handler never
holds that mutex and the thread is in process context.

## Probe Error Cleanup

If `devm_request_irq()` fails:

- The tasklet should be killed.
- Pending work should be canceled.
- The probe should return the IRQ error.

The example uses devres for memory, register mapping, and IRQ cleanup.
`devm_request_irq()` releases the IRQ during device removal.

## Remove Sequence

For the hard IRQ + tasklet/workqueue example:

1. Disable sensor interrupt generation.
2. Disable Linux IRQ and wait for active hard handler.
3. Kill pending tasklet.
4. Cancel pending/running work.
5. Re-enable Linux IRQ before devres releases it.

The re-enable balances `disable_irq()` before devres automatically frees the
IRQ during device removal.

For the threaded alternative:

1. Disable sensor interrupt generation.
2. Disable Linux IRQ.
3. Let devres free the threaded IRQ.
4. Ensure the threaded handler has completed.

`free_irq()`/devres IRQ release handles threaded handler synchronization.

## Sample Preservation

The platform example schedules tasklet and workqueue for the same latest
temperature.
Repeated interrupts can overwrite the latest sample before deferred callbacks
run. Work items can also coalesce.

For every-sample preservation, use:

- A ring buffer
- A FIFO
- A queued work item per sample
- A hardware FIFO
- A producer/consumer design

The example is intentionally simple and demonstrates execution context,
not a production sensor FIFO.
