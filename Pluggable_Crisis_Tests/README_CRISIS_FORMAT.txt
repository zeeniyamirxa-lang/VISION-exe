VISION.exe — Pluggable Crisis Scenario Format
=============================================

Overview
--------
Each `.json` file in this folder represents a standalone pluggable crisis
scenario for VISION.exe's 4 OS subsystems:
  1. CpuCore      (CPU Scheduling: FCFS, SJF, Priority, Round Robin)
  2. MemoryCore   (Memory Allocation: First Fit, Best Fit, Worst Fit)
  3. DeadlockCore (Resource Allocation Graph: Cycle Detection & Recovery)
  4. SyncCore     (Thread Synchronization: Unprotected vs Mutex / Semaphore)

Included Test Files
-------------------
- crisis_01_cpu_convoy.json         (1 module failing:  75% -> 100%)
- crisis_02_memory_waste.json       (1 module failing:  75% -> 100%)
- crisis_03_deadlock_rag.json       (1 module failing:  75% -> 100%)
- crisis_04_thread_race.json        (1 module failing:  75% -> 100%)
- crisis_05_two_modules_failure.json (2 modules failing: 50% -> 100%)
- crisis_06_all_four_failure.json   (4 modules failing: 0%  -> 100%)

How to Run
----------
Option A: Launch `vision.exe` and choose `6. Load Pluggable Crisis File (.json)`.
Option B: Run `vision.exe --crisis Pluggable_Crisis_Tests\<filename>.json`.
