# Interrupt Source Walkthrough

This document describes the general Linux interrupt path. Exact file names and
functions vary by kernel release and architecture.

## 1. Hardware to Interrupt Controller

The device raises an interrupt line or sends an MSI/MSI-X message. The
interrupt controller:

1. Accepts the source.
2. Applies masking and priority.
3. Routes the event to a CPU.
4. Sends a CPU interrupt request.

Controller-specific code is under `arch/*`, `drivers/irqchip/`, and
`kernel/irq/`.

## 2. CPU Entry

The CPU detects the interrupt and uses an architecture-specific entry:

- x86-64: IDT entry and `common_interrupt`
- ARM64: exception entry and IRQ exception handling
- RISC-V: trap entry and IRQ dispatch

The architecture entry saves registers, establishes kernel context, and calls
the generic IRQ dispatch code.

## 3. Generic IRQ Dispatch

The generic IRQ layer finds the `irq_desc` for the Linux IRQ number.

Typical call chain:

```text
handle_irq()
  -> generic_handle_irq()
     -> generic_handle_irq_desc()
        -> handle_irq_event()
           -> handle_irq_event_percpu()
              -> irqaction->handler()
```

The exact chain can differ for level-triggered, edge-triggered, chained,
per-CPU, and threaded IRQs.

## 4. IRQ Handler Chain

For a shared IRQ, `irq_desc->action` is a chain of `irqaction` entries.

The generic core calls handlers in order:

```text
for each irqaction:
    ret = handler(irq, dev_id)
    if ret == IRQ_HANDLED:
        handled = true
```

For a shared IRQ, each handler must verify whether the interrupt belongs to its
device. Returning `IRQ_HANDLED` without verification can prevent other
handlers from seeing the interrupt.

## 5. Handler Return

The generic IRQ core records:

- Whether any handler returned `IRQ_HANDLED`
- Whether the IRQ was spurious
- Per-CPU interrupt counts
- Threaded handler wakeups

If no handler recognizes the interrupt, the kernel may mark it spurious.
Repeated spurious interrupts can disable the IRQ.

## 6. `irq_exit()`

After the handler chain returns, the kernel calls `irq_exit()` or equivalent
architecture code.

This phase:

- Marks the hard IRQ context as ending.
- Processes pending softirqs if appropriate.
- Allows rescheduling.
- Returns to the interrupted context.

Softirq processing may happen on the exit path. This is why interrupt exit
can perform more work than the hard IRQ handler.

## 7. Softirq Processing

The softirq scheduler:

1. Checks pending softirq bits.
2. Runs each pending softirq.
3. Rechecks for newly pending work.
4. Returns control to the caller.

Softirqs can be raised from:

- Hard IRQ handlers
- Other softirqs
- Process context
- Timer callbacks

They must not sleep.

## 8. Threaded IRQ

For `request_threaded_irq()`:

```text
primary handler
  -> return IRQ_WAKE_THREAD
  -> kernel wakes threaded handler
     -> threaded handler runs in kernel thread
```

The primary handler may be a hard IRQ handler. The threaded handler runs with
a scheduler context and may sleep.

## 9. User-Space Signal Delivery

User-space signals use a separate path:

```text
kernel event
  -> signal_pending() state
  -> return to user space
  -> kernel checks pending signals
  -> prepares signal frame
  -> enters sigaction() handler
```

The signal handler runs in user mode. The kernel restores the interrupted
process state after the handler returns.

The hardware IRQ and signal are not one direct call chain. The kernel performs
the device work and separately decides to deliver a signal.

## 10. Source Map

Typical locations:

| Area | Typical source |
|---|---|
| Generic IRQ core | `kernel/irq/` |
| IRQ descriptors | `kernel/irq/irqdesc.c` |
| IRQ handler dispatch | `kernel/irq/handle.c` |
| IRQ chip operations | `kernel/irq/chip.c` |
| IRQ affinity | `kernel/irq/manage.c` |
| Softirq core | `kernel/softirq.c` |
| Timer softirq | `kernel/time/timer.c` |
| Architecture entry | `arch/*/kernel/` |
| Interrupt controllers | `drivers/irqchip/` |
| IRQ APIs | `include/linux/interrupt.h` |
| Generic IRQ API | `include/linux/irq.h` |

Exact paths vary by kernel release.

## 11. Trace a Real Interrupt

Use a controlled test device:

1. Record `/proc/interrupts` before the test.
2. Trigger one device event.
3. Record `/proc/interrupts` after the test.
4. Observe `irq_handler_entry` and `irq_handler_exit`.
5. Observe softirq or tasklet events.
6. Identify the handler name.
7. Explain every deferred callback.

Do not trace an unknown IRQ in a production system.
