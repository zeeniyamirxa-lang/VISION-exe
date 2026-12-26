# VISION.exe — System Architecture

**Project:** VISION.exe — Interactive Operating System Recovery Simulator (`OS-B-05`)  
**Author:** Zeeniya

---

## 1. High-Level Architecture

`VISION.exe` follows a **layered modular architecture** where `src/main.cpp` and `include/ui_theme.h` form the **VisionQuest / E.D.I.T.H. Narrative & Presentation Layer**, delegating OS simulations to four independent subsystem namespaces (`CpuCore`, `MemoryCore`, `DeadlockCore`, `SyncCore`) backed by shared data structures in `include/types.h`.

```mermaid
flowchart TD
    User(["Operator / Terminal I/O"])

    subgraph Shell["Presentation & Story Wrapper Layer"]
        Main["src/main.cpp<br/>E.D.I.T.H. Recovery HUD & Integrity State (0%–100%)"]
        UI["include/ui_theme.h (namespace UI)<br/>ANSI/UTF-8 Setup, Crisis Intro, E.D.I.T.H. Wave,<br/>Tactical Telemetry, VISION Online Banner"]
    end

    subgraph Cores["OS Subsystem Modules"]
        CPU["CpuCore<br/>include/scheduling.h + src/scheduling.cpp<br/>FCFS, SJF, Priority, Round Robin"]
        MEM["MemoryCore<br/>include/memory.h + src/memory.cpp<br/>First/Best/Worst Fit, Coalescing"]
        DL["DeadlockCore<br/>include/deadlock.h + src/deadlock.cpp<br/>Deadlock & RAG"]
        SYNC["SyncCore<br/>include/sync.h + src/sync.cpp<br/>Race Demo, Mutex, Semaphore"]
    end

    subgraph Shared["Shared Domain Models"]
        Types["include/types.h<br/>struct Process, struct MemoryBlock"]
    end

    subgraph Tests["Verification"]
        TestSuite["tests/run_tests.cpp<br/>Standalone C++20 Test Runner"]
    end

    User <--> Main
    Main --> UI
    Main -->|"Option 1: CpuCore::run()"| CPU
    Main -->|"Option 2: MemoryCore::run()"| MEM
    Main -->|"Option 3: DeadlockCore::run()"| DL
    Main -->|"Option 4: SyncCore::run()"| SYNC

    CPU --> UI
    MEM --> UI
    DL --> UI
    SYNC --> UI

    CPU --> Types
    MEM --> Types

    TestSuite -.-> CPU
    TestSuite -.-> MEM
    TestSuite -.-> DL
    TestSuite -.-> SYNC
```

---

## 2. Module & Ownership Map

| Layer / Module | Files | Namespace | Owner | Responsibility |
| :--- | :--- | :--- | :--- | :--- |
| **Story & HUD** | `src/main.cpp`, `include/ui_theme.h` | `UI` | Zeeniya | Boot/restoration animations, UTF-8/ANSI setup, integrity tracking (`cpuFixed`, `memFixed`, `deadlockFixed`, `syncFixed`), main menu |
| **Shared Types** | `include/types.h` | Global | Shared | `Process` (`id`, `name`, `arrivalTime`, `burstTime`, `priority`, `remainingTime`, `waitingTime`, `turnaroundTime`) and `MemoryBlock` |
| **Cognitive Core** | `include/scheduling.h`, `src/scheduling.cpp` | `CpuCore` | Zeeniya | FCFS, Non-Preemptive SJF, Non-Preemptive Priority, Round Robin, ASCII Gantt chart, metrics table |
| **Memory Matrix** | `include/memory.h`, `src/memory.cpp` | `MemoryCore` | Mustafa | Contiguous allocation (`First`/`Best`/`Worst Fit`), block splitting, deallocation coalescing, fragmentation stats |
| **Logic Paradox** | `include/deadlock.h`, `src/deadlock.cpp` | `DeadlockCore` | Mustafa | Resource Allocation Graph (RAG) cycle detection and deadlock recovery |
| **Neural Sync** | `include/sync.h`, `src/sync.cpp` | `SyncCore` | Ibrahim | Multi-threaded counter race demo vs. `std::mutex` and `std::counting_semaphore<1>` recovery |
| **Test Suite** | `tests/run_tests.cpp` | Global | Ibrahim | Standalone automated assertions across all 4 modules |

---

## 3. Control & Integrity Flow

1. `main()` calls `UI::playCrisisIntro()` (4 AI alerts + E.D.I.T.H. wave) and initializes 4 local recovery flags (`false`).
2. Each iteration computes `integrity = (cpuFixed + memFixed + deadlockFixed + syncFixed) * 25` and renders the E.D.I.T.H. Tactical Recovery HUD.
3. Selecting options `1–4` invokes the corresponding `*::run()` entry point, sets its flag to `true`, and prints an E.D.I.T.H. recovery confirmation.
4. The first time `integrity` reaches `100%`, `UI::playVisionRestored()` displays the `VISION IS BACK ONLINE` restoration screen.
