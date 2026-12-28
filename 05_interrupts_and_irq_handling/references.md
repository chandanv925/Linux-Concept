# Interrupt References

Use the kernel source and documentation matching the kernel version being
studied.

## Kernel Documentation

- `Documentation/core-api/genericirq.rst`
- `Documentation/core-api/irq/irqflags-tracing.rst`
- `Documentation/driver-api/interrupts.rst`
- `Documentation/trace/ftrace.rst`
- `Documentation/trace/events.rst`
- `Documentation/admin-guide/README.rst`

## Kernel Source

- `include/linux/interrupt.h`
- `include/linux/irq.h`
- `kernel/irq/`
- `kernel/softirq.c`
- `kernel/irq/manage.c`
- `kernel/irq/handle.c`
- `kernel/irq/chip.c`
- `arch/*/kernel/`
- `drivers/irqchip/`

## Man Pages

- `sigaction(2)`
- `signal(7)`
- `signal-safety(7)`
- `kill(2)`
- `pthread_sigmask(3)`
- `sigsuspend(2)`

## Key Kernel APIs

- `request_irq()`
- `request_threaded_irq()`
- `free_irq()`
- `enable_irq()`
- `disable_irq()`
- `disable_irq_nosync()`
- `tasklet_setup()`
- `tasklet_schedule()`
- `workqueue`
- `irq_work_queue()`
- `local_bh_disable()`
- `local_bh_enable()`

## Safety

Never use a random IRQ number in a production system. Confirm ownership,
hardware routing, and the kernel release before registering a handler.
