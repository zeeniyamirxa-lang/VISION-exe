# VISION.exe — Module Flowcharts & Viva Notes (Mustafa Rasheed)

**Author:** Mustafa Rasheed  
**Modules Covered:**
- **Week 1:** Memory Allocation (`MemoryCore`)
- **Week 2:** Deadlock / Resource Allocation Graph (`DeadlockCore`)

---

## 1. Memory Allocation Module (`MemoryCore`)

### 1.1 Main Menu Flow (`MemoryCore::run()`)

```mermaid
flowchart TD
    A["Start MemoryCore::run()"] --> B["Print module header (UI::printModuleHeader)"]
    B --> C["Create local MemoryManager (default: 100, 500, 200, 300, 600)"]
    C --> D["Display Memory Matrix menu"]
    D --> E{"Read user choice"}
    E -->|"1"| F["Initialize memory (default / single block / custom)"]
    E -->|"2"| G["Choose strategy (First / Best / Worst Fit), PID, size"]
    E -->|"3"| H["Deallocate process and auto-coalesce"]
    E -->|"4"| I["Display memory map table, layout strip & stats"]
    E -->|"5"| J["Display fragmentation statistics"]
    E -->|"0 or EOF"| K["Return to VISION.exe main menu"]
    E -->|"Invalid"| L["Print error message"]
    F --> D
    G --> D
    H --> D
    I --> D
    J --> D
    L --> D
```

### 1.2 Allocation Strategies & Dynamic Splitting

```mermaid
flowchart TD
    A["allocate*(processId, size)"] --> B{"processId > 0 and size > 0?"}
    B -->|"No"| Z["Return false"]
    B -->|"Yes"| C{"Which strategy?"}
    C -->|"First Fit"| D["Scan blocks from index 0; pick FIRST free block with size >= request"]
    C -->|"Best Fit"| E["Scan ALL free blocks with size >= request; pick SMALLEST block"]
    C -->|"Worst Fit"| F["Scan ALL free blocks with size >= request; pick LARGEST block"]
    D --> G{"Suitable block found?"}
    E --> G
    F --> G
    G -->|"No"| Z
    G -->|"Yes"| H["allocateBlockAt(index, processId, size)"]
    H --> I["Save oldStart and remaining = block.size - size"]
    I --> J["Mark block allocated (size = request, processId)"]
    J --> K["Append AllocationRecord (requested == allocated)"]
    K --> L{"remaining > 0?"}
    L -->|"Yes"| M["Insert new FREE block at index + 1 (start = oldStart + size, size = remaining)"]
    L -->|"No"| N["Return true (exact fit, no leftover block)"]
    M --> N
```

### 1.3 Deallocation, Automatic Coalescing & Fragmentation

```mermaid
flowchart TD
    A["deallocate(processId)"] --> B{"processId > 0?"}
    B -->|"No"| Z["Return false"]
    B -->|"Yes"| C["Mark all blocks owned by processId as FREE (processId = -1)"]
    C --> D{"At least one block freed?"}
    D -->|"No"| Z
    D -->|"Yes"| E["Remove AllocationRecord entries for processId"]
    E --> F["Call coalesce()"]
    F --> G["Set i = 0"]
    G --> H{"i + 1 < blocks.size()?"}
    H -->|"No"| K["Return true (all adjacent free blocks merged)"]
    H -->|"Yes"| I{"blocks[i] and blocks[i+1] both FREE?"}
    I -->|"Yes"| J["blocks[i].size += blocks[i+1].size; erase blocks[i+1]"]
    J --> H
    I -->|"No"| M["i = i + 1"]
    M --> H
```

**Fragmentation Formulas:**
- `Internal Fragmentation = sum(allocatedSize - requestedSize)` across active allocations (`0` under exact dynamic splitting).
- `External Fragmentation = totalFreeMemory - largestFreeBlock`.

| Algorithm | Selection Rule | Time Complexity | Key Trade-off |
|-----------|----------------|-----------------|---------------|
| First Fit | First free block that fits | `O(n)` | Fast, creates small holes near the front |
| Best Fit | Smallest free block that fits | `O(n)` | Preserves large blocks, leaves tiny leftovers |
| Worst Fit | Largest free block that fits | `O(n)` | Leaves bigger leftovers, consumes largest hole |

---

## 2. Deadlock / RAG Module (`DeadlockCore`)

### 2.1 Main Menu Flow (`DeadlockCore::run()`)

```mermaid
flowchart TD
    A["Start DeadlockCore::run()"] --> B["Print module header (UI::printModuleHeader)"]
    B --> C["Create local DeadlockManager & load classic 2-process preset"]
    C --> D["Display Deadlock / RAG menu"]
    D --> E{"Read user choice"}
    E -->|"1"| F["Load sample scenario (2-proc / 3-proc / safe / multi-cycle)"]
    E -->|"2"| G["Add request edge (P -> R)"]
    E -->|"3"| H["Add allocation edge (R -> P)"]
    E -->|"4"| I["Display RAG edges & adjacency list"]
    E -->|"5"| J["Run 3-color DFS & print cycle path or SAFE"]
    E -->|"6"| K["Recover via Process Termination & verify"]
    E -->|"7"| L["Recover via Resource Preemption & verify"]
    E -->|"8"| M["Clear / reset graph"]
    E -->|"0 or EOF"| N["Return to VISION.exe main menu"]
    E -->|"Invalid"| O["Print error message"]
    F --> D
    G --> D
    H --> D
    I --> D
    J --> D
    K --> D
    L --> D
    M --> D
    O --> D
```

### 2.2 3-Color DFS Cycle Detection (`detectDeadlock()`)

```mermaid
flowchart TD
    A["Build adjacency list: P -> R (request), R -> P (allocation)"] --> B["Set color[node] = 0 (WHITE) for all nodes"]
    B --> C["For each node with color == 0"]
    C --> D["dfsFindCycle(node)"]
    D --> E["Mark color[node] = 1 (GRAY); push node to path"]
    E --> F["For each neighbor of node"]
    F --> G{"color[neighbor]?"}
    G -->|"0 (WHITE)"| H["Recurse dfsFindCycle(neighbor)"]
    H -->|"Cycle found"| I["Return true with cyclePath"]
    H -->|"No cycle"| F
    G -->|"1 (GRAY) - back edge!"| J["Extract path from neighbor to end + append neighbor"]
    J --> I
    G -->|"2 (BLACK)"| F
    F -->|"All neighbors done"| K["Pop node from path; mark color[node] = 2 (BLACK)"]
    K --> L{"More WHITE nodes?"}
    L -->|"Yes"| C
    L -->|"No"| M["Return hasDeadlock = false (SAFE)"]
```

### 2.3 Deadlock Recovery & Post-Recovery Verification

```mermaid
flowchart TD
    A["Deadlock detected in RAG"] --> B{"Choose recovery method"}
    B -->|"Process Termination"| C["Validate PID exists in RAG"]
    C -->|"Invalid"| Z["actionApplied = false; show error"]
    C -->|"Valid"| D["Remove all R -> P and P -> R edges for PID; erase PID"]
    B -->|"Resource Preemption"| E["Validate resource R is currently allocated"]
    E -->|"Not allocated"| Z
    E -->|"Allocated to P"| F["Remove allocation edge R -> P; add request edge P -> R"]
    D --> G["Re-run detectDeadlock() (3-color DFS)"]
    F --> G
    G --> H{"Any cycle remains?"}
    H -->|"No"| I["RECOVERY SUCCESS: deadlockResolved = true"]
    H -->|"Yes"| J["PARTIAL RECOVERY: deadlockResolved = false; print remainingCycle"]
```

**Key Viva Notes (Single-Instance RAG):**
- **Node types:** Process nodes (`P1, P2, ...`) and single-instance Resource nodes (`R1, R2, ...`).
- **Directed edges:** Request edge `P -> R` (process waits for resource) and Allocation edge `R -> P` (resource held by process).
- **Deadlock theorem:** In a **single-instance** RAG, a directed cycle is both a **necessary and sufficient** condition for deadlock.
- **DFS complexity:** `O(V + E)`, where `V = |Processes| + |Resources|` and `E = |Request Edges| + |Allocation Edges|`.
- **Why preemption breaks the cycle:** Removing `R -> P` leaves resource `R` with **out-degree 0** (unallocated), so no cycle can pass through `R` even though the rolled-back process waits on `R` again via `P -> R`.
- **Verification:** Both recovery methods automatically re-run `detectDeadlock()`, so multi-cycle graphs accurately report partial recovery until every cycle is removed.
