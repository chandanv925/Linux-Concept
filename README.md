# Linux Kernel — Complete Learning Syllabus

A structured, progressive learning repository for understanding the Linux
kernel from fundamental operating-system concepts to architecture,
subsystems, debugging, and contribution workflows.

> This README is the master index. Each numbered module will be added one at a
> time, with focused notes, diagrams, source-code references, experiments,
> and runnable examples.

## Learning Objectives

After completing this syllabus, you should be able to:

- Explain how the kernel boots, initializes, and runs user programs.
- Trace system calls from user space through the syscall layer into kernel
  subsystems.
- Understand processes, threads, scheduling, synchronization, memory, and
  interrupts.
- Explain virtual memory, page tables, allocation, swapping, and memory
  reclaim.
- Understand VFS, filesystem implementations, block I/O, and storage stacks.
- Explain networking from sockets through protocol layers and device drivers.
- Read and navigate Linux kernel source code confidently.
- Build, configure, boot, debug, and modify a Linux kernel.
- Analyze kernel crashes, hangs, races, leaks, and performance problems.
- Prepare a safe, well-tested kernel patch and understand upstream workflows.

## Prerequisites

- Basic C programming and pointers
- Basic Linux command-line usage
- Basic computer architecture: CPU, RAM, cache, registers, and instructions
- Elementary data structures and algorithms
- Optional: assembly language and operating-system theory

## Recommended Learning Sequence

1. Foundations and kernel architecture
2. Kernel source, build, and boot
3. Processes, scheduling, and interrupts
4. Synchronization and locking
5. Time and timers
6. Memory management
7. System calls and user/kernel interaction
8. VFS and filesystems
9. Block, I/O, and storage
10. Networking
11. Device drivers and device model
12. Security and isolation
13. Debugging and performance
14. Testing and contribution

Do not skip the foundations. Kernel development requires a solid understanding
of concurrency, memory, and hardware behavior.

---

# Master Syllabus and Index

## 00 — Foundations

**Goal:** Build the vocabulary and mental model required for kernel study.

### Topics

- What an operating system and kernel are
- Kernel space versus user space
- Privilege levels and CPU modes
- Monolithic kernel design
- Linux kernel architecture overview
- Kernel, modules, and user-space programs
- Kernel configuration and compile-time choices
- Kernel ABI and API
- Stable, long-term-support, and development releases
- Linux distributions and the upstream kernel

### Outcomes

- Explain where the kernel begins and ends.
- Distinguish a kernel interface from an implementation detail.
- Describe why Linux uses a monolithic design with loadable modules.

### Folder

`00_foundations/`

---

## 01 — Kernel Source, Build, and Development Environment

**Goal:** Learn to navigate, configure, build, and run the kernel safely.

### Topics

- Kernel source-tree layout
- `Kconfig`, `Makefile`, and Kbuild
- Configuration targets: `defconfig`, `menuconfig`, `nconfig`
- Architecture-specific code
- Cross-compilation
- Kernel and module compilation
- Initramfs and initrd
- QEMU and virtual-machine setup
- Running a custom kernel
- Kernel versioning and source tags
- Git workflow for kernel source
- Coding style and checkpatch

### Practical Work

- Download a stable kernel source tree.
- Configure a minimal kernel for QEMU.
- Build a kernel and initramfs.
- Boot a custom kernel.
- Build and load a simple out-of-tree module.

### Folder

`01_source_build_and_environment/`

---

## 02 — Boot and Initialization

**Goal:** Understand how hardware becomes a running Linux system.

### Topics

- Firmware and bootloader responsibilities
- Boot protocol and kernel entry
- Compressed kernel decompression
- Architecture setup
- Early memory and console setup
- Kernel command-line parsing
- `start_kernel()` and initialization phases
- SMP and CPU bring-up
- Interrupt-controller initialization
- Timer initialization
- Memory initialization
- Scheduler initialization
- VFS and root filesystem setup
- `init` process and user-space handoff
- `initramfs` and switch-root

### Practical Work

- Trace the boot sequence from the bootloader to PID 1.
- Compare a normal boot with an initramfs boot.
- Use kernel command-line parameters to alter boot behavior.

### Folder

`02_boot_and_initialization/`

---

## 03 — Processes, Threads, and Namespaces

**Goal:** Understand the kernel's execution-unit and isolation model.

### Topics

- Task representation: `task_struct`
- Processes, threads, and tasks
- PID and process namespaces
- `fork`, `vfork`, and `clone`
- `execve` and executable loading
- `exit` and zombie processes
- Parent/child relationships
- PID allocation and PID namespaces
- Thread groups
- Credentials and user namespaces
- Mount, network, IPC, UTS, and cgroup namespaces
- Kernel threads
- Workqueues
- User-mode helper processes

### Practical Work

- Inspect `/proc` process information.
- Observe process and thread relationships.
- Experiment with namespaces and containers.
- Trace `fork`, `clone`, and `execve`.

### Folder

`03_processes_threads_and_namespaces/`

---

## 04 — Scheduling

**Goal:** Understand how the kernel decides which runnable task executes.

### Topics

- Scheduler architecture
- Runqueues and scheduling classes
- CFS and virtual runtime
- Real-time scheduling classes
- Deadline scheduling
- Idle task and idle policy
- Context switches
- Preemption and voluntary scheduling
- Priority, nice values, and CPU affinity
- SMP load balancing
- CPU topology
- Scheduler domains
- Groups and task migration
- CPU cgroups
- Scheduler debugging and tracing
- Latency, throughput, and fairness

### Practical Work

- Observe scheduling with `perf`, `ftrace`, and scheduler traces.
- Compare CFS and real-time behavior.
- Measure scheduling latency.

### Folder

`04_scheduling/`

---

## 05 — Interrupts, Exceptions, and IRQ Handling

**Goal:** Understand asynchronous hardware events and CPU exception handling.

### Topics

- Exceptions, faults, traps, and interrupts
- Interrupt descriptor table
- IRQ vectors and interrupt controllers
- Hardware interrupts
- IRQ handlers and top halves
- Softirqs and tasklets
- Workqueues
- Threaded interrupts
- Interrupt affinity and balancing
- NMI and watchdog interrupts
- Deferred work
- Interrupt context restrictions
- IRQ disabled and preemption-disabled states
- Kernel stack usage

### Practical Work

- Inspect `/proc/interrupts`.
- Trace an interrupt through an interrupt controller and handler.
- Compare softirq, tasklet, and workqueue behavior.

### Folder

`05_interrupts_and_irq_handling/`

---

## 06 — Synchronization and Locking

**Goal:** Develop reliable concurrency designs for kernel code.

### Topics

- Atomic operations
- Spinlocks and raw spinlocks
- Mutexes
- Semaphores
- RW-semaphores
- Reader/writer locks
- `completion`
- Seqlocks
- RCU
- Lockdep
- Lock ordering
- Deadlocks and livelocks
- Priority inversion
- Sleepable versus non-sleepable contexts
- Per-CPU variables
- Memory barriers and ordering
- Race detection

### Practical Work

- Create examples for spinlock, mutex, RCU, and atomic operations.
- Use lockdep to detect invalid lock usage.
- Analyze a deliberate race and fix it.

### Folder

`06_synchronization_and_locking/`

---

## 07 — Time, Timers, and Clock Events

**Goal:** Understand kernel timekeeping and delayed execution.

### Topics

- Wall clock and monotonic clocks
- `ktime` and time namespaces
- Clock sources
- Clock events
- Tick and no-Hz kernels
- High-resolution timers
- Timer wheel and timer trees
- Periodic timers
- Timeout handling
- Jiffies
- POSIX clocks
- Timers in process and network code
- Timekeeping and suspend/resume

### Folder

`07_time_timers_and_clock_events/`

---

## 08 — Memory Management

**Goal:** Understand physical and virtual memory from hardware to kernel APIs.

### Topics

- Physical and virtual address spaces
- CPU paging and MMU
- Page tables
- Four-/five-level paging
- Address-space layout
- `vm_area_struct`
- Page faults
- Demand paging
- Page allocation: buddy allocator
- SLAB, SLUB, and SLOB allocators
- `kmalloc`, `kfree`, `vmalloc`, and `alloc_pages`
- Per-CPU allocator behavior
- High memory and DMA memory
- NUMA
- Memory zones
- Page cache
- Reclaim and LRU
- Swapping and zswap
- Compaction
- Huge pages and transparent huge pages
- Memory cgroups
- OOM killer
- KSM
- Memory protection and isolation

### Practical Work

- Trace a page fault.
- Compare allocation APIs.
- Inspect `/proc/meminfo`, `/proc/zoneinfo`, and `/proc/buddyinfo`.
- Measure allocator and reclaim behavior.

### Folder

`08_memory_management/`

---

## 09 — System Calls and User/Kernel Boundary

**Goal:** Trace requests from user programs into kernel implementation.

### Topics

- libc wrappers and syscall entries
- Architecture syscall tables
- Syscall entry and exit
- Syscall arguments and ABI
- `copy_to_user` and `copy_from_user`
- Access checks and security hooks
- `ioctl`, `fcntl`, and `poll`
- `ptrace`
- Seccomp
- BPF syscall interface
- Syscall auditing
- Compatibility syscalls
- User-mode access and fault handling

### Practical Work

- Add a demonstration syscall or module interface.
- Trace a syscall with `strace`, `ftrace`, and BPF.
- Compare a libc call with its raw syscall.

### Folder

`09_system_calls_and_user_kernel_boundary/`

---

## 10 — Virtual Filesystem and Filesystems

**Goal:** Understand the common filesystem interface and filesystem implementations.

### Topics

- VFS objects: inode, dentry, superblock, file
- Mount namespaces and mount trees
- Lookup, dentry cache, and path resolution
- File operations and inode operations
- `open`, `read`, `write`, `seek`, and `close`
- `stat`, permissions, ACLs, and xattrs
- Filesystem registration
- Journaling and transaction design
- Ext4 internals
- XFS internals
- Btrfs concepts
- OverlayFS
- Tmpfs and ramfs
- Procfs and sysfs
- Pseudo-filesystems
- Filesystem notifications
- POSIX and Linux filesystem semantics

### Practical Work

- Trace a file read through VFS and a filesystem.
- Inspect mounts and namespace behavior.
- Compare ext4, XFS, tmpfs, procfs, and overlayfs.

### Folder

`10_vfs_and_filesystems/`

---

## 11 — Block I/O, Storage, and Device I/O

**Goal:** Understand data movement from filesystems to storage hardware.

### Topics

- Block-layer architecture
- Block devices and partitions
- Request queues
- Bio and request structures
- I/O schedulers
- Direct I/O
- Buffered I/O
- Page cache integration
- DMA
- SCSI and NVMe
- MultiQueue block I/O
- Device-mapper
- LVM
- RAID and MD
- Filesystem I/O
- I/O control and statistics
- Latency and throughput analysis

### Folder

`11_block_io_and_storage/`

---

## 12 — Networking

**Goal:** Understand Linux networking from sockets to hardware.

### Topics

- Socket families and socket buffers
- BSD socket API
- Network namespaces
- Protocol registration
- TCP/IP and UDP
- Packet traversal through network layers
- Routing and forwarding
- Netfilter and nftables
- Network interfaces and qdiscs
- Traffic control
- eBPF/XDP
- Ethernet and PHY handling
- NIC drivers and NAPI
- DMA and receive/transmit queues
- Network statistics
- Network policy and security

### Practical Work

- Trace a packet from socket to NIC and back.
- Inspect routing, netfilter, and qdisc state.
- Build a minimal virtual network namespace topology.

### Folder

`12_networking/`

---

## 13 — Device Drivers and the Device Model

**Goal:** Understand how kernel drivers connect hardware and subsystems.

### Topics

- Linux device model
- `struct device`, `bus_type`, and `class`
- Device trees and ACPI
- Platform drivers
- Character devices
- Block devices
- Network drivers
- PCI and USB
- I2C and SPI
- GPIO and interrupts
- DMA mappings
- Power management
- Runtime PM
- Sysfs exposure
- Uevents and userspace device management
- Driver probing and removal
- Module lifecycle

### Practical Work

- Build a character-device example.
- Create a platform-driver example.
- Inspect `/sys` and `/dev`.
- Trace probe/remove behavior.

### Folder

`13_device_drivers_and_device_model/`

---

## 14 — Modules and Kernel APIs

**Goal:** Understand loadable kernel modules and stable internal interfaces.

### Topics

- Module metadata and licensing
- Module loading and unloading
- Module parameters
- Symbol export and versioning
- Module dependencies
- Init and exit functions
- Out-of-tree module constraints
- Kernel API conventions
- `container_of`
- Reference counting
- Error handling and cleanup
- Module debugging

### Folder

`14_modules_and_kernel_apis/`

---

## 15 — Security, Isolation, and Access Control

**Goal:** Understand kernel security boundaries and enforcement.

### Topics

- Credentials and capabilities
- UID/GID and groups
- Linux Security Modules
- SELinux and AppArmor concepts
- Seccomp
- Namespaces
- Cgroups
- DAC and MAC
- Access-control checks
- Kernel attack surface
- Kernel address-space isolation
- KASLR and mitigations
- Signed modules
- Secure Boot
- BPF security controls
- Container isolation boundaries

### Folder

`15_security_and_isolation/`

---

## 16 — Cgroups and Resource Control

**Goal:** Understand resource accounting and control.

### Topics

- Cgroup v1 and cgroup v2
- Cgroup hierarchy
- Controllers
- CPU and CPU-set controllers
- Memory controller
- I/O controller
- PIDs controller
- Freezer and device controllers
- Cgroup namespaces
- Resource delegation
- Container integration

### Folder

`16_cgroups_and_resource_control/`

---

## 17 — eBPF and Tracing

**Goal:** Understand programmable kernel observability and safe kernel extensions.

### Topics

- eBPF architecture
- BPF programs and maps
- BPF verifier
- JIT compilation
- BPF hooks and attach points
- BPF helpers
- BPF tracing
- Kprobes and uprobes
- Tracepoints
- Perf events
- `ftrace`
- BPF tools and BCC
- eBPF networking
- Security and resource limits

### Practical Work

- Create a small tracing BPF program.
- Trace syscall, scheduling, or I/O events.
- Compare `ftrace`, perf, and BPF.

### Folder

`17_ebpf_and_tracing/`

---

## 18 — Debugging, Testing, and Fault Analysis

**Goal:** Learn to diagnose kernel failures systematically.

### Topics

- Kernel logs and `dmesg`
- `WARN_ON`, `BUG_ON`, and panic
- Oops and panic reports
- Stack traces
- Kernel crash dumps
- KASAN
- KMSAN
- UBSAN
- KFENCE
- KCSAN
- Lockdep
- Ftrace and trace-cmd
- KGDB and QEMU debugging
- Kernel probes
- Sysrq
- Live debugging
- Reproducers and bisecting
- Kernel selftests
- KUnit
- Static analysis
- Regression testing

### Practical Work

- Produce and analyze a controlled kernel warning.
- Debug a kernel module with QEMU and GDB.
- Use KASAN to diagnose a memory bug.
- Run relevant kernel selftests.

### Folder

`18_debugging_testing_and_fault_analysis/`

---

## 19 — Performance and Profiling

**Goal:** Measure kernel behavior and optimize based on evidence.

### Topics

- CPU profiling
- Sampling and instrumentation
- `perf`
- Flame graphs
- Scheduler latency
- Memory allocation costs
- Cache misses
- NUMA effects
- I/O latency
- Network throughput
- Lock contention
- Context-switch costs
- Tracepoints and BPF
- Benchmark methodology
- Avoiding measurement bias

### Folder

`19_performance_and_profiling/`

---

## 20 — Architecture-Specific Kernel Code

**Goal:** Understand how generic kernel code interacts with CPU architectures.

### Topics

- Architecture directory structure
- x86-64 internals
- ARM64 internals
- RISC-V concepts
- Assembly entry paths
- Exception handling
- Context switching
- Page-table formats
- CPU feature detection
- SMP bring-up
- Architecture-specific timers
- Interrupt controllers
- Cross-architecture portability

### Folder

`20_architecture_specific_code/`

---

## 21 — Kernel Contribution and Upstream Workflow

**Goal:** Learn to make and submit maintainable kernel changes.

### Topics

- Kernel coding style
- Patch formatting
- Commit-message conventions
- Signed-off-by
- `checkpatch`
- Review expectations
- Maintainer hierarchy
- Mailing lists
- Stable-tree rules
- Backports
- ABI compatibility
- Regression policy
- Documentation requirements
- Patch submission workflow
- Responding to review

### Practical Work

- Prepare a small documentation or driver fix.
- Run `checkpatch`.
- Build and test the change.
- Write a complete patch description.

### Folder

`21_contribution_and_upstream_workflow/`

---

# Planned Repository Structure

The repository will use one numbered directory per major topic. Each topic
directory will contain a local `README.md`, focused notes, diagrams, examples,
and references.

```text
Linux-Consept/
├── README.md
├── 00_foundations/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 01_source_build_and_environment/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   ├── scripts/
│   └── references.md
├── 02_boot_and_initialization/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 03_processes_threads_and_namespaces/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 04_scheduling/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 05_interrupts_and_irq_handling/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 06_synchronization_and_locking/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 07_time_timers_and_clock_events/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 08_memory_management/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 09_system_calls_and_user_kernel_boundary/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 10_vfs_and_filesystems/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 11_block_io_and_storage/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 12_networking/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 13_device_drivers_and_device_model/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   ├── scripts/
│   └── references.md
├── 14_modules_and_kernel_apis/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 15_security_and_isolation/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 16_cgroups_and_resource_control/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 17_ebpf_and_tracing/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   ├── scripts/
│   └── references.md
├── 18_debugging_testing_and_fault_analysis/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   ├── scripts/
│   └── references.md
├── 19_performance_and_profiling/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   ├── scripts/
│   └── references.md
├── 20_architecture_specific_code/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   └── references.md
├── 21_contribution_and_upstream_workflow/
│   ├── README.md
│   ├── notes/
│   ├── diagrams/
│   ├── examples/
│   ├── scripts/
│   └── references.md
├── resources/
│   ├── books.md
│   ├── official-docs.md
│   ├── kernel-source-map.md
│   └── glossary.md
├── labs/
│   ├── README.md
│   ├── qemu/
│   ├── kernel-build/
│   ├── debugging/
│   └── tracing/
└── templates/
    ├── module-readme-template.md
    ├── experiment-template.md
    └── source-trace-template.md
```

## Directory Purpose

| Directory | Purpose |
|---|---|
| `00_foundations/` to `21_contribution_and_upstream_workflow/` | Ordered kernel-learning modules |
| `notes/` | Detailed Markdown explanations for each module |
| `diagrams/` | Architecture, call-flow, state, and data-flow diagrams |
| `examples/` | Small, focused source-code examples |
| `scripts/` | Build, setup, tracing, and automation scripts |
| `references.md` | Module-specific official sources and source-code pointers |
| `resources/` | Shared books, documentation, glossary, and source-map |
| `labs/` | Larger end-to-end experiments and environments |
| `templates/` | Reusable document formats for consistent notes |

---

# Recommended Module Format

Every module directory should follow this format:

```text
MODULE/
├── README.md
├── notes/
│   ├── 01_concepts.md
│   ├── 02_source_walkthrough.md
│   ├── 03_design_and_tradeoffs.md
│   └── 04_common_mistakes.md
├── diagrams/
│   └── architecture.md
├── examples/
│   └── demo.c
├── scripts/
│   └── setup.sh
└── references.md
```

Each module's `README.md` should contain:

1. Learning goals
2. Prerequisites
3. Concepts
4. Kernel source-code map
5. Call-flow or data-flow explanation
6. Experiments
7. Common misconceptions
8. Debugging checklist
9. Review questions
10. Next module

---

# Kernel Source-Code Map

Use this map to find the relevant implementation after completing each concept
module.

| Area | Typical source locations |
|---|---|
| Architecture entry and CPU support | `arch/` |
| Block and storage subsystems | `block/`, `drivers/block/` |
| Core kernel and kernel threads | `kernel/` |
| Memory management | `mm/` |
| Filesystem core | `fs/` |
| Networking core | `net/` |
| Network and hardware drivers | `drivers/net/`, `drivers/` |
| Security | `security/` |
| Cryptography | `crypto/` |
| Virtualization | `virt/` |
| Device drivers | `drivers/` |
| Platform-independent interfaces | `include/linux/` |
| Architecture interfaces | `include/asm-*` or `arch/*/include/` |
| Kernel documentation | `Documentation/` |
| Kernel selftests | `tools/testing/selftests/` |
| Kernel tools | `tools/` |
| Samples and examples | `samples/` |
| Build configuration | `Kconfig`, `Makefile`, `scripts/` |

> Exact source locations change between kernel releases. Always verify paths
> against the kernel version being studied.

---

# Study Method for Every Topic

Use the following cycle for each module:

1. **Concept:** Read the topic overview and build a mental model.
2. **Map:** Find the relevant kernel source directories and structures.
3. **Trace:** Follow one real call or data path end to end.
4. **Experiment:** Run a minimal example or observe behavior.
5. **Measure:** Use logs, traces, counters, or profiling.
6. **Break:** Create a safe, controlled failure or race.
7. **Debug:** Diagnose the failure using kernel tools.
8. **Document:** Record the call flow, source references, and conclusions.
9. **Review:** Answer the review questions without looking at notes.
10. **Connect:** Explain how the topic interacts with the next module.

---

# Suggested Hands-On Lab Progression

## Lab 1 — Minimal Kernel Environment

- Install a kernel build toolchain.
- Build a minimal kernel with QEMU.
- Boot into a minimal initramfs.
- Inspect kernel logs.

## Lab 2 — Module Development

- Write a simple loadable module.
- Add parameters and exported state.
- Load, inspect, unload, and debug the module.

## Lab 3 — Process and Scheduling Trace

- Trace `fork`, `execve`, context switches, and scheduler events.
- Compare CPU affinity and priorities.

## Lab 4 — Memory Fault Trace

- Observe page faults and allocation behavior.
- Inspect memory zones and reclaim.
- Use KASAN or KFENCE for a controlled memory error.

## Lab 5 — Filesystem and I/O Trace

- Trace `open`, `read`, and `write`.
- Follow VFS, page cache, block I/O, and device operations.

## Lab 6 — Network Packet Trace

- Create network namespaces.
- Trace a packet through routing, netfilter, qdisc, and the NIC.

## Lab 7 — Driver Development

- Build a character-device module.
- Expose attributes through sysfs.
- Add error handling and cleanup.

## Lab 8 — Debugging and Bisection

- Reproduce a controlled kernel bug.
- Capture logs and stack traces.
- Use Git bisect or a focused source comparison to identify the cause.

---

# Core Tools

| Tool | Purpose |
|---|---|
| `gcc` / `clang` | Kernel and module compilation |
| `make` / Kbuild | Kernel build system |
| `QEMU` | Safe virtual-machine kernel testing |
| `GDB` / KGDB | Kernel debugging |
| `ftrace` / `trace-cmd` | Function and event tracing |
| `perf` | CPU, scheduler, memory, and I/O profiling |
| `BPF` / `bpftrace` | Dynamic tracing and kernel observability |
| `strace` | User-space syscall tracing |
| `KASAN` / KFENCE | Memory-error detection |
| `KCSAN` | Data-race detection |
| `Lockdep` | Locking-rule and deadlock detection |
| `KUnit` | In-kernel unit testing |
| `checkpatch` | Patch-style validation |

---

# Review Checklist

Before moving to the next module, confirm that you can:

- Explain the topic in plain language.
- Draw the main architecture or call flow.
- Identify the relevant source directories and structures.
- Trace one real operation from entry to completion.
- Explain at least one design tradeoff.
- Identify relevant synchronization and memory requirements.
- Run or describe a practical experiment.
- Explain common failure modes.
- Name the relevant debugging tools.
- Link the topic to previous and next modules.

---

# Learning Rules

- Study one kernel version consistently within a module.
- Prefer official kernel documentation and source code.
- Separate kernel interfaces from implementation details.
- Never test destructive kernel changes on a production machine.
- Use QEMU or a disposable virtual machine for experiments.
- Record kernel versions, configuration, and commands.
- Reproduce problems before attempting fixes.
- Treat concurrency, memory ownership, and error cleanup as first-class design
  concerns.
- Document source-code paths and line references for every major trace.

---

# Status

This repository currently starts with the master syllabus. Modules will be
added one at a time in numbered order.

**Current phase:** `00_foundations`

**Next step:** Create `00_foundations/README.md` and its initial notes,
diagrams, examples, and references.
