# Topic 07 — Zones and NUMA Diagram

## Zone/Node Layout

```mermaid
flowchart TD
    RAM[Physical RAM] --> NODE0[NUMA Node 0]
    RAM --> NODE1[NUMA Node 1]
    NODE0 --> DMA[DMA Zone]
    NODE0 --> DMA32[DMA32 Zone]
    NODE0 --> NORMAL[NORMAL Zone]
    NODE0 --> MOVABLE[MOVABLE Zone]
    NODE1 --> NORMAL1[NORMAL Zone]
    NODE1 --> MOVABLE1[MOVABLE Zone]
```

## Allocation Selection

```mermaid
flowchart TD
    API[Allocation Request] --> FLAGS[GFP / Node Mask]
    FLAGS --> NODE{Preferred Node}
    NODE --> ZONELIST[Node Zonelist]
    ZONELIST --> ZONE[Preferred Zone]
    ZONE --> WATER{Watermark OK?}
    WATER -->|Yes| PAGE[Return Page]
    WATER -->|No| FALLBACK[Fallback Zone/Node]
    FALLBACK --> RECLAIM[Reclaim/Compact]
    RECLAIM --> PAGE
    RECLAIM --> FAIL[Allocation Failure]
```

## NUMA Policy

```mermaid
flowchart TD
    CPU[Current CPU] --> LOCAL[Local Node]
    CPU --> POLICY{Memory Policy}
    POLICY -->|Default/Local| LOCAL
    POLICY -->|Preferred| PREF[Preferred Node]
    POLICY -->|Bind| BIND[Allowed Node Set]
    POLICY -->|Interleave| INTER[Round-Robin Nodes]
    LOCAL --> PAGE[Physical Page]
    PREF --> PAGE
    BIND --> PAGE
    INTER --> PAGE
```
