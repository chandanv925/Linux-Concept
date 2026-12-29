# Topic 18 — OOM Flow Diagram

## Global OOM

```mermaid
flowchart TD
    ALLOC[Allocation fails] --> RECLAIM[Reclaim/compact]
    RECLAIM --> OK{Enough memory?}
    OK -->|Yes| RETRY[Retry allocation]
    OK -->|No| OOM[out_of_memory]
    OOM --> BADNESS[oom_badness]
    BADNESS --> SELECT[select_bad_process]
    SELECT --> VICTIM[OOM victim]
    VICTIM --> KILL[oom_kill_process]
    KILL --> REPLAY[Retry allocation]
```

## Cgroup OOM

```mermaid
flowchart TD
    LIMIT[memory.max/high exceeded] --> RECLAIM[Cgroup reclaim]
    RECLAIM --> OK{Memory freed?}
    OK -->|Yes| CONTINUE[Continue]
    OK -->|No| CGOOM[mem_cgroup_oom]
    CGOOM --> SELECT[Select cgroup victim]
    SELECT --> KILL[OOM kill]
    KILL --> EVENTS[memory.events]
```

## Score

```mermaid
flowchart TD
    PROCESS[Process] --> RSS[RSS/page tables]
    PROCESS --> SWAP[Swap usage]
    PROCESS --> ADJ[oom_score_adj]
    PROCESS --> CGROUP[Cgroup usage]
    RSS --> BADNESS[oom_badness]
    SWAP --> BADNESS
    ADJ --> BADNESS
    CGROUP --> BADNESS
    BADNESS --> SELECT[Victim selection]
```
