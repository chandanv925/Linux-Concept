# Interrupt Flow Diagrams

## Hardware Interrupt

```mermaid
flowchart TD
    D[Device] --> IC[Interrupt Controller]
    IC --> CPU[CPU Interrupt Request]
    CPU --> VE[Architecture Interrupt Entry]
    VE --> GI[Generic IRQ Dispatch]
    GI --> DESC[irq_desc Lookup]
    DESC --> ACT[irqaction Chain]
    ACT --> H[Registered IRQ Handler]
    H --> RET{Return Value}
    RET -->|IRQ_HANDLED| EXIT[irq_exit]
    RET -->|IRQ_NONE| SPUR[Spurious IRQ Check]
    RET -->|IRQ_WAKE_THREAD| THREAD[Wake Threaded Handler]
    EXIT --> SOFT[Pending Softirq Processing]
    SOFT --> RESUME[Resume Interrupted Context]
    THREAD --> T[Threaded IRQ Handler]
    T --> RESUME
```

## User-Space Signal

```mermaid
flowchart TD
    EVENT[Kernel Event or Another Process] --> PEND[Set Pending Signal]
    PEND --> RET[Return to User Mode]
    RET --> CHECK[Kernel Checks Pending Signals]
    CHECK --> FRAME[Prepare Signal Frame]
    FRAME --> HANDLER[User sigaction Handler]
    HANDLER --> RESTORE[Restore Interrupted Process State]
    RESTORE --> CONTINUE[Continue Process]
```

## Deferred Work Selection

```mermaid
flowchart TD
    NEED[Deferred work required] --> SLEEP{May sleep?}
    SLEEP -->|Yes| LATENCY{Latency-sensitive?}
    LATENCY -->|Yes| TIRQ[Threaded IRQ]
    LATENCY -->|No| WQ[Workqueue]
    SLEEP -->|No| SIZE{Small and serialized?}
    SIZE -->|Yes| TASK[Tasklet]
    SIZE -->|No| SOFT[Softirq]
```

## Interrupt Context Rules

```mermaid
flowchart LR
    C[Interrupt Context] --> NO1[No sleep]
    C --> NO2[No mutex]
    C --> NO3[No user-space access]
    C --> NO4[No blocking allocation]
    C --> YES1[Atomic state]
    C --> YES2[Spinlocks]
    C --> YES3[Minimal acknowledgement]
    C --> YES4[Schedule deferred work]
```
