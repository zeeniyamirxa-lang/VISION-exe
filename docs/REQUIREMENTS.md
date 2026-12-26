# VISION.exe — Requirement Engineering

**Project:** VISION.exe — Interactive Operating System Recovery Simulator (`OS-B-05`)  
**Author:** Zeeniya  
**Language / Standard:** C++20 (Standard Library only)

---

## 1. Functional Requirements (FRs)

### Core Shell & Narrative HUD (`main.cpp`, `ui_theme.h`)
- **FR-1 (Crisis Boot & E.D.I.T.H. Intro):** On startup, the system shall play a crisis diagnostic broadcast (`playCrisisIntro()`) reporting subsystem failures across `[J.A.R.V.I.S.]`, `[F.R.I.D.A.Y.]`, `[Dum-E]`, and `[U]`, followed by the E.D.I.T.H. pixel-art wave sequence (`playEdithWave()`).
- **FR-2 (Interactive Recovery Dashboard):** The main terminal shall display a box-drawn E.D.I.T.H. Tactical Recovery HUD showing:
  - Live system integrity percentage (`0%`, `25%`, `50%`, `75%`, `100%`) and a color-coded Unicode progress bar.
  - A Tactical Telemetry status box (`CRITICAL`, `RECOVERING`, `OPTIMAL`).
  - Live status tags (`[CORRUPTED]`/`[FRAGMENTED]`/`[DEADLOCKED]`/`[RACE ERROR]` → `[STABILIZED]`) for all 4 subsystems.
- **FR-3 (Subsystem Navigation & Restoration):** The user shall be able to launch any of the 4 OS subsystems (`1–4`), replay the crisis broadcast (`5`), or exit (`0`). Completing a subsystem updates its flag and triggers the `VISION IS BACK ONLINE` restoration screen (`playVisionRestored()`) upon reaching `100%` integrity for the first time.

### Subsystem 1 — Cognitive Core: CPU Scheduling (`CpuCore`)
- **FR-4 (Scheduling Algorithms):** The module shall simulate **FCFS**, **Non-Preemptive SJF**, **Non-Preemptive Priority Scheduling** (lower number = higher priority), and **Round Robin** (with user-specified time quantum `>= 1`).
- **FR-5 (Process Input Modes):** The user shall be able to load a 5-process preset (`P1`–`P5`) or enter custom processes (`1–15` processes with `Arrival Time >= 0`, `Burst Time >= 1`, and `Priority 1–100` for Priority Scheduling).
- **FR-6 (Gantt Chart & Metrics):** For every simulation, the module shall handle CPU `IDLE` gaps, render an aligned ASCII Gantt chart, and print a metrics table (`PID`, `Process`, `PRI`, `AT`, `BT`, `CT`, `TAT`, `WT`) with `Average Turnaround Time` and `Average Waiting Time`.

### Subsystem 2 — Memory Matrix: Memory Allocation (`MemoryCore`)
- **FR-7 (Memory Initialization):** The user shall be able to initialize memory using the default layout (`100, 500, 200, 300, 600`), a single contiguous block, or custom block sizes.
- **FR-8 (Contiguous Allocation & Splitting):** The module shall allocate processes using **First Fit**, **Best Fit**, or **Worst Fit**, splitting leftover free space into a new free block.
- **FR-9 (Deallocation & Coalescing):** The module shall deallocate a process by `PID`, coalesce adjacent free blocks, display the memory map, and report fragmentation statistics.

### Subsystem 3 — Logic Paradox: Deadlock & RAG (`DeadlockCore`)
- **FR-10 (Deadlock Detection & Recovery):** The module shall detect deadlocks (Resource Allocation Graph cycle detection / Banker's safe-state check) and support recovery actions.

### Subsystem 4 — Neural Sync: Thread Synchronization (`SyncCore`)
- **FR-11 (Race Condition vs. Synchronized Recovery):** The module shall demonstrate lost updates in an unprotected multi-threaded shared counter (`runSharedCounterRace`), compare against a private-counter baseline (`runPrivateCounters`), and recover all updates using `std::mutex` (`runMutexCounter`) and `std::counting_semaphore<1>` (`runSemaphoreCounter`).

---

## 2. Non-Functional Requirements (NFRs)

- **NFR-1 (Zero External Dependencies):** The entire project shall compile with standard **C++20** (`g++ -std=c++20 -pthread -Iinclude src/*.cpp`) without third-party libraries.
- **NFR-2 (Cross-Platform Terminal Support):** Terminal UTF-8 encoding and ANSI escape sequences shall work on Windows (`SetConsoleOutputCP(CP_UTF8)` + `ENABLE_VIRTUAL_TERMINAL_PROCESSING`) as well as Linux/macOS terminals.
- **NFR-3 (Input Validation & Fault Tolerance):** All numeric menus and parameter prompts shall reject non-numeric characters, negative numbers, and out-of-range values without crashing or entering infinite loops.
- **NFR-4 (Modularity & File Isolation):** Each OS subsystem shall remain encapsulated in its own namespace (`CpuCore`, `MemoryCore`, `DeadlockCore`, `SyncCore`) and `.h`/`.cpp` pair, sharing only `types.h` and `ui_theme.h`.
- **NFR-5 (Responsiveness):** Startup and transition animations shall complete within ~2–4 seconds so live demonstrations remain responsive.

---

## 3. Use Case Diagram

```mermaid
flowchart LR
    Operator(["Operator / Student"])

    subgraph VISION["VISION.exe System Recovery Simulator"]
        UC1(["View Crisis Intro & E.D.I.T.H. HUD"])
        UC2(["Run CPU Scheduling<br/>(FCFS / SJF / Priority / RR)"])
        UC3(["Manage Memory Matrix<br/>(First / Best / Worst Fit & Coalesce)"])
        UC4(["Analyze Logic Paradox<br/>(Deadlock Detection & Recovery)"])
        UC5(["Run Neural Sync<br/>(Race Demo, Mutex & Semaphore)"])
        UC6(["Achieve 100% System Restoration"])
    end

    Operator --> UC1
    Operator --> UC2
    Operator --> UC3
    Operator --> UC4
    Operator --> UC5
    UC2 -.->|"updates cpuFixed (+25%)"| UC6
    UC3 -.->|"updates memFixed (+25%)"| UC6
    UC4 -.->|"updates deadlockFixed (+25%)"| UC6
    UC5 -.->|"updates syncFixed (+25%)"| UC6
```
