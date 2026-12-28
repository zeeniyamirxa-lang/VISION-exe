# VISION.exe

**OS-B-05 | Interactive Operating System Recovery Simulator**

VISION.exe is a C++20 terminal simulator for four operating-system concepts. The E.D.I.T.H. dashboard presents each subsystem as a recovery task and tracks progress from 0% to 100%. It is an educational simulation, not a real operating system.

## Modules

| Menu | Module | Features |
|---|---|---|
| 1 | Cognitive Core | FCFS, non-preemptive SJF, non-preemptive priority, Round Robin, Gantt charts, turnaround and waiting times |
| 2 | Memory Matrix | First Fit, Best Fit, Worst Fit, splitting, deallocation/coalescing, fragmentation |
| 3 | Logic Paradox | Single-instance resource allocation graph, DFS cycle detection, termination and resource preemption |
| 4 | Neural Sync | Private counters, lost-update race, mutex and one-permit semaphore recovery |
| 5 | Replay | Crisis broadcast |
| 0 | Exit | Shut down simulator |

## Build and run

Use a modern compiler with C++20 threads, barrier and semaphore support (GCC 11+ recommended; tested on GCC 14.2). No third-party C++ libraries are required. Run commands from the repository root.

### Windows PowerShell (modern MinGW-w64 / MSYS2 UCRT64)

```powershell
g++ -std=c++20 -pthread -Iinclude src/main.cpp src/scheduling.cpp src/memory.cpp src/deadlock.cpp src/sync.cpp -o VISION.exe
.\VISION.exe
g++ -std=c++20 -pthread -Iinclude tests/run_tests.cpp src/scheduling.cpp src/memory.cpp src/deadlock.cpp src/sync.cpp -o run_tests.exe
.\run_tests.exe
```

### Linux / macOS (C++20-capable GCC or compatible compiler/library)

```bash
g++ -std=c++20 -pthread -Iinclude src/main.cpp src/scheduling.cpp src/memory.cpp src/deadlock.cpp src/sync.cpp -o vision
./vision
g++ -std=c++20 -pthread -Iinclude tests/run_tests.cpp src/scheduling.cpp src/memory.cpp src/deadlock.cpp src/sync.cpp -o run_tests
./run_tests
```

The test executable deliberately excludes `src/main.cpp` because it has its own main function. A passing suite returns exit code 0; a failed check returns 1. The 41 cases cover seven CPU, fourteen memory, twelve deadlock and eight synchronization scenarios. ANSI/UTF-8 terminal support is recommended.

## Quick demonstration

- CPU: select 1, choose FCFS and load the preset; return to dashboard with 0.
- Memory: select 2; option 2, strategy 1, PID 1, size 212; view the map (4) and return (0).
- Deadlock: select 3; option 5 detects the classic cycle; option 6 then 1 terminates an automatically chosen victim; return (0).
- Synchronization: select 4, then 4 to compare all modes. Four workers request 40,000 increments. The race loses updates; both fixes preserve all operations. Return (0).
- The dashboard marks subsystems as stabilized upon returning from their menus; it is a narrative progress indicator, not an independent correctness test.

## Team contributions

| Member | Responsibility |
|---|---|
| Zeeniya | CPU scheduling, recovery dashboard, E.D.I.T.H. UI, requirements, architecture and CPU cases |
| Mustafa Rasheed | Memory allocation, deadlock/RAG, recovery methods, flowcharts and test cases |
| Ibrahim Zahid (F2024-0550) | Thread synchronization, mutex/semaphore recovery, integrated automated tests, README, sync logs and final report |

## Documentation

- [Requirements](docs/REQUIREMENTS.md)
- [Architecture](docs/ARCHITECTURE.md)
- [CPU test cases](docs/CPU_TEST_CASES.md)
- [Memory and deadlock test cases](docs/mustafa_test_cases.md)
- [Memory and deadlock flowcharts](docs/mustafa_flowcharts.md)
- [Synchronization logs](docs/SYNC_LOGS.md)
- [Final project report](docs/VISION_Final_Report.pdf)

For contribution workflow, see [CONTRIBUTING.md](CONTRIBUTING.md).
