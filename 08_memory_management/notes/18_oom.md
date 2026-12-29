# Topic 18 — OOM Killer

## Learning Goal

Understand global/cgroup OOM, `oom_score`, `oom_score_adj`, badness,
victim selection, OOM replay, panic behavior, overcommit, and ARM
embedded/server risks.

---

# 1. What Is OOM?

OOM means out of memory.

Linux enters OOM handling when:

- Allocation cannot reclaim enough.
- Cgroup limit is exceeded.
- Swap unavailable.
- Memory pressure severe.
- Huge-page allocation fails.
- DMA allocation fails.
- Overcommit policy allows commitment but physical memory is unavailable.

The hardware does not choose an OOM victim.

Linux software:

- Computes badness.
- Selects victim.
- Kills process.
- Replays allocation.
- Reports OOM event.

---

# 2. Global OOM

Global OOM is system-wide memory exhaustion.

Flow:

```text
allocation fails
    -> reclaim
    -> compaction
    -> OOM
    -> select_bad_process
    -> oom_badness
    -> oom_kill_process
    -> kill victim
    -> retry allocation
```

Global OOM may:

- Kill a process.
- Panic if configured.
- Retry allocation.
- Continue.

---

# 3. Cgroup OOM

Cgroup OOM occurs when cgroup limit/reclaim fails.

Flow:

```text
memory.current > memory.max/high
    -> cgroup reclaim
    -> reclaim fails
    -> mem_cgroup_oom
    -> select victim in cgroup
    -> kill
    -> memory.events oom/oom_kill
```

OOM group kill:

- Kills all processes in cgroup group.
- Depends on configuration.
- Can reduce repeated OOM.

---

# 4. OOM Score

`/proc/<pid>/oom_score`:

- Current badness score
- Higher means more likely victim
- Depends on memory use
- Depends on process role

`/proc/<pid>/oom_score_adj`:

- Adjustment from -1000 to 1000
- `-1000` disables OOM killing
- Positive increases likelihood
- Negative reduces likelihood

The exact score calculation changes by kernel.

---

# 5. Badness

OOM badness considers:

- RSS
- Swap
- Page tables
- Process memory
- Cgroup usage
- Root privileges
- OOM score adjustment
- Process role
- Killed status
- Child memory

The exact formula changes by kernel.

`oom_badness` computes score.

`select_bad_process` selects victim.

---

# 6. OOM Victim

`oom_kill_process`:

- Marks victim.
- Sends SIGKILL.
- Records OOM event.
- Can kill group.
- Can retry.

The victim may:

- Be a process with large memory.
- Be a process with high score.
- Be a child/process group.
- Be protected by `oom_score_adj=-1000`.
- Be a cgroup OOM victim.

---

# 7. OOM Replay

After a victim is killed:

- Linux reclaims memory.
- Allocation can retry.
- OOM handling can replay.
- The allocation may succeed.
- The allocation may fail again.

OOM replay is Linux policy.

---

# 8. Panic on OOM

`panic_on_oom`:

- `0`: never panic
- `1`: panic on global OOM
- `2`: panic on any OOM

The exact values vary.

`vm.panic_on_oom`:

- Controls panic behavior.
- May be disabled.
- May be affected by cgroup OOM.

---

# 9. Overcommit

`vm.overcommit_memory`:

- `0`: heuristic
- `1`: always overcommit
- `2`: strict commit limit

`vm.overcommit_ratio`:

- Ratio for strict overcommit.

Overcommit:

- Allows virtual memory commitment.
- Does not guarantee physical RAM.
- Can create OOM later.

ARM embedded systems:

- Low RAM.
- No swap.
- Strict overcommit may fail early.
- Heuristic may allow OOM later.

---

# 10. OOM and Swap

Without swap:

- Anonymous pages cannot reclaim.
- OOM likely under pressure.

With swap:

- Anonymous pages can swap.
- Storage latency.
- zswap can avoid disk.
- OOM may be delayed.

With zram:

- Compressed RAM.
- CPU compression.
- OOM may be delayed.

---

# 11. ARM Hardware Insight

ARM hardware:

- Memory controller supplies RAM.
- DMA buffers may pin memory.
- SMMU/IOMMU maps device IOVA.
- Server ARM NUMA affects reclaim.
- Embedded ARM may have low RAM/no swap.

Linux:

- Computes badness.
- Selects victim.
- Applies cgroup OOM.
- Sends SIGKILL.
- Reports OOM event.
- Applies panic policy.

ARM hardware does not choose victim.

---

# 12. Safe Observer

[`examples/18_oom_observe.c`](../examples/18_oom_observe.c):

- Reads `/proc/self/oom_score`
- Reads `/proc/self/oom_score_adj`
- Reads `/proc/self/status`
- Reads `/proc/sys/vm/overcommit_memory`
- Reads `/proc/sys/vm/overcommit_ratio`
- Reads `/proc/sys/vm/panic_on_oom`
- Reads `/proc/sys/vm/oom_kill_allocating_task`
- Does not allocate pressure
- Does not write oom_score_adj
- Does not trigger OOM

Build/run:

```bash
cd examples
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    18_oom_observe.c -o 18_oom_observe
./18_oom_observe
```

The observer is read-only.

---

# 13. Hardware/Software Matrix

| Item | ARM hardware | Linux software |
|---|---|---|
| Memory exhaustion | RAM/controller | Linux OOM |
| Badness | Hardware does not compute | Linux oom_badness |
| Victim | Hardware does not choose | Linux select_bad_process |
| SIGKILL | Hardware does not send | Linux oom_kill_process |
| Panic | Hardware does not decide | Linux panic_on_oom |
| Overcommit | Hardware does not decide | Linux policy |
| Cgroup OOM | Hardware does not know | Linux cgroup OOM |
| Swap | Storage controller | Linux swap/zswap |

---

# 14. Common Misconceptions

## OOM Kills the Largest Process

Not always. Badness uses multiple factors.

## oom_score_adj=-1000 Guarantees No Kill

It disables OOM killing for that process.

## OOM Always Panics

False. Panic depends on configuration.

## Overcommit Means Physical RAM Exists

False. It allows virtual commitment.

## Hardware Chooses OOM Victim

False. Linux software selects.

---

# 15. Review Questions

1. What is global OOM?
2. What is cgroup OOM?
3. What is oom_score?
4. What is oom_score_adj?
5. What is badness?
6. What is OOM replay?
7. What is panic_on_oom?
8. What is overcommit?
9. Why can no swap increase OOM?
10. Who chooses OOM victim?

---

# 16. Next Topic

Topic 19 — Protection, Isolation, and Kernel Hardening.

After Topic 18:

- Global/cgroup OOM is clear.
- Badness/victim selection is clear.
- Overcommit/panic behavior is clear.
- The next topic follows memory protection/isolation/hardening.
