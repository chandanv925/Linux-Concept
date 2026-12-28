# Interrupt Concepts

## 1. Interrupts Are Control-Flow Changes

An interrupt is an asynchronous control-flow change. The CPU stops executing
the current instruction stream, enters a kernel interrupt path, handles the
event, and resumes the interrupted instruction stream.

The interrupted code may be:

- A user-space process
- A kernel thread
- Another kernel interrupt handler
- Idle task code

The kernel must preserve CPU state and restore it correctly.

## 2. Exceptions and Interrupts

An exception is caused by CPU instruction execution:

- Page fault
- Divide error
- Invalid opcode
- Debug exception
- General protection fault

A hardware interrupt is generated externally:

- Network packet arrival
- Disk completion
- Timer expiration
- Keyboard or mouse event
- PCI device event

Both use CPU exception-entry machinery, but their source and recovery rules
differ.

## 3. Interrupt Controller

A device normally asserts a line to an interrupt controller. The controller:

- Prioritizes interrupts
- Masks and unmasks sources
- Routes interrupts to CPUs
- Converts device lines into IRQ numbers or vectors

Modern systems may use:

- APIC or x2APIC
- GIC
- MSI/MSI-X
- GPIO interrupt controllers
- Platform-specific interrupt controllers

The Linux generic IRQ layer is above the controller-specific implementation.

## 4. Linux IRQ Descriptor

The generic IRQ subsystem uses an `irq_desc` for each Linux IRQ. It contains:

- IRQ number and status
- Interrupt controller chip operations
- Affinity and CPU mask
- Action chain for shared IRQs
- Depth and masking state
- Statistics and diagnostics
- Per-CPU state

An `irqaction` describes a registered handler:

- Handler function
- Device identifier
- Handler name
- Flags
- Threaded handler, if used

The generic IRQ core calls the registered handler chain.

## 5. Hard IRQ Handler

A hard IRQ handler runs in interrupt context. It is the top half.

Design rules:

- Keep it short.
- Do not sleep.
- Do not acquire a mutex.
- Do not perform general filesystem or network I/O.
- Avoid repeated printing.
- Acknowledge or clear the hardware event.
- Schedule deferred work for expensive processing.

The handler return value tells the generic IRQ core whether it handled the
interrupt.

## 6. Softirq

A softirq is a deferred kernel mechanism. It runs after the hard IRQ path,
usually when the kernel exits interrupt context or explicitly enables
bottom-half processing.

Softirq types include:

- Network RX/TX
- Block I/O
- Timer
- Tasklet
- High-priority tasklet
- RCU

Softirqs can run on multiple CPUs but each softirq type is serialized per CPU.

## 7. Tasklet

A tasklet is a softirq-based callback.

Properties:

- Runs in softirq context.
- Cannot sleep.
- A tasklet is serialized against itself.
- It can run on one CPU at a time.
- It is suitable for small deferred device work.

Tasklets are being replaced by other mechanisms in some subsystems, but they
remain useful for learning the deferred interrupt model.

## 8. Threaded IRQ

`request_threaded_irq()` can register:

- A primary hard IRQ handler
- A threaded handler

The primary handler performs minimal acknowledgement and returns
`IRQ_WAKE_THREAD`. The kernel wakes the threaded handler to perform slower
work.

Threaded IRQ handlers:

- Run in a kernel thread.
- Can sleep.
- Have a scheduler context.
- Can use mutexes and blocking APIs.

They are useful for devices requiring more work than a hard IRQ handler can
perform safely.

## 9. Workqueue

A workqueue runs a callback in a kernel worker thread.

It is appropriate when:

- Work may sleep.
- Work may perform I/O.
- Work is not latency-critical enough for a tasklet.
- Work can be delayed by scheduling.

Use a dedicated workqueue for latency-sensitive or resource-controlled work.
The system workqueue is convenient but shared with other kernel components.

## 10. User-Space Signals

Signals are not hardware interrupts.

The kernel can send a signal to a process because of:

- Another process
- A terminal event
- A timer
- A fault
- A kernel-generated condition

The process may:

- Ignore the signal
- Execute a `sigaction()` handler
- Terminate
- Stop or continue
- Use a default action

Signals are asynchronous relative to normal process execution. The handler
must use async-signal-safe operations.

## 11. Interrupt Priority and Latency

Interrupt latency is the time from hardware assertion to the start of the
registered handler.

It depends on:

- CPU interrupt masking
- Interrupt-controller routing
- Architecture entry cost
- Existing interrupt handlers
- Spinlocks and critical sections
- CPU frequency and power transitions
- Real-time scheduling configuration

Handler latency is the time spent inside the handler. Long handlers increase
the latency seen by other interrupts.

## 12. Interrupt Affinity

IRQ affinity is the CPU mask that determines where an IRQ may be handled.

Benefits:

- Predictable CPU placement
- Better cache locality
- Isolation from latency-sensitive tasks
- Improved balancing

Risks:

- One CPU becomes overloaded
- Cache misses increase
- Scheduling and NUMA topology are ignored
- Affinity is changed without measuring behavior

Measure before changing affinity.

## 13. Interrupt Storm

An interrupt storm occurs when an IRQ fires continuously or faster than the
system can handle.

Common causes:

- Hardware does not clear the interrupt
- Wrong interrupt acknowledgement order
- Handler returns `IRQ_HANDLED` for an interrupt it did not own
- Shared IRQ handler mismatch
- Faulty device or interrupt-controller configuration

An interrupt storm can starve user processes and other kernel work.

## 14. NMI

An NMI is a non-maskable interrupt. It is used for:

- Watchdog events
- Critical hardware error reporting
- Some debugging and profiling mechanisms

NMI handlers have stricter rules and may not use normal IRQ APIs.

## 15. Safe Kernel Development

For interrupt experiments:

- Use a disposable VM.
- Use a kernel with debugging features.
- Avoid random IRQ numbers.
- Verify hardware ownership.
- Keep handlers minimal.
- Record the kernel version and configuration.
- Use `request_irq()` failure checks.
- Free every registered IRQ.
- Test module unload repeatedly.
