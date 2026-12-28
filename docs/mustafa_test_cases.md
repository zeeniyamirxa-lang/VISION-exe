# VISION.exe — Test Cases & Results (Mustafa Rasheed)

**Author:** Mustafa Rasheed  
**Modules Covered:**
- **Week 1:** Memory Allocation (`include/memory.h`, `src/memory.cpp` — `namespace MemoryCore`)
- **Week 2:** Deadlock / RAG (`include/deadlock.h`, `src/deadlock.cpp` — `namespace DeadlockCore`)

**Date Executed:** 2026-12-28  
**Summary:** **26 / 26 unit tests PASSED** (14 Memory + 12 Deadlock), plus interactive CLI smoke tests passed.

> **Compiler Environment Note:**  
> Standard team build command: `g++ -std=c++20 -pthread src/*.cpp -Iinclude -o vision`  
> The local machine used for this run has **MinGW.org GCC 6.3.0 (2016)**, which rejects `-std=c++20`. All source files use strictly standard C++20-compatible syntax (no extensions, no external libraries, no global variables) and compiled with **exit code 0 and zero warnings** using:
> ```powershell
> g++ -std=c++14 -Wall -Wextra -Wpedantic src/main.cpp src/memory.cpp src/scheduling.cpp src/deadlock.cpp src/sync.cpp -Iinclude -o vision.exe
> ```
> Re-run the exact `-std=c++20` command on GCC 10+ / Clang 12+ / MSYS2 UCRT64 / GitHub Codespaces before final submission.

---

## 1. Week 1 — Memory Allocation (`MemoryCore`)

Covers initialization, First Fit, Best Fit, Worst Fit, dynamic splitting, deallocation, coalescing (previous, next, both), internal/external fragmentation, and error handling.

| ID | Category | Test Title | Test Input | Expected Output | Actual Output | Status |
|----|----------|------------|------------|-----------------|---------------|--------|
| **M-01** | Normal | Default memory layout initialization | Default constructor | 5 blocks, `total=1700`, `largestFree=600`, `extFrag=1100`, `intFrag=0` | 5 blocks, `total=1700`, `largestFree=600`, `extFrag=1100`, `intFrag=0` | **PASS** |
| **M-02** | Normal | First Fit allocation & splitting | `{100,500,200,300,600}`; `P1=212, P2=417, P3=112, P4=426` | `P1,P2,P3` succeed; `P4` fails; `alloc=741, free=959, extFrag=659, intFrag=0` | `P1=OK,P2=OK,P3=OK,P4=FAIL`; `alloc=741, free=959, extFrag=659, intFrag=0` | **PASS** |
| **M-03** | Normal | Best Fit allocation & splitting | `{100,500,200,300,600}`; `P1=212, P2=417, P3=112, P4=426` | All 4 succeed; `alloc=1167, free=533, largest=174, extFrag=359, intFrag=0` | `All=OK`; `alloc=1167, free=533, largest=174, extFrag=359, intFrag=0` | **PASS** |
| **M-04** | Normal | Worst Fit allocation & splitting | `{100,500,200,300,600}`; `P1=212, P2=417, P3=112, P4=426` | `P1,P2,P3` succeed; `P4` fails; `alloc=741, free=959, extFrag=659, intFrag=0` | `P1=OK,P2=OK,P3=OK,P4=FAIL`; `alloc=741, free=959, extFrag=659, intFrag=0` | **PASS** |
| **M-05** | Edge | Exact fit creates no 0-size leftover block | `{500,200,300}`; Best Fit `P1=200` | 3 blocks, `P1` at `addr=500 size=200` | 3 blocks, `P1` at `addr=500 size=200` | **PASS** |
| **M-06** | Edge | Minimum 1-unit allocation split | `{100}`; First Fit `P1=1` | 2 blocks: `[P1:1 @0]`, `[FREE:99 @1]` | 2 blocks: `[P1:1 @0]`, `[FREE:99 @1]` | **PASS** |
| **M-07** | Edge | Completely filled memory block | `{1000}`; `P1=400, P2=600` | `alloc=1000, free=0, extFrag=0, intFrag=0` | `alloc=1000, free=0, extFrag=0, intFrag=0` | **PASS** |
| **M-08** | Failure | External fragmentation rejects request | `{600}`; alloc `200×3`, free `P1` & `P3`, request `P4=300` | `P4` fails; `free=400, largest=200, extFrag=200` | `P4=FAIL`; `free=400, largest=200, extFrag=200` | **PASS** |
| **M-09** | Normal | Coalesce with previous free block | `{600}`; alloc `P1,P2,P3` (`200` ea); free `P1` then `P2` | 2 blocks: `[FREE:400]`, `[P3:200]` | 2 blocks: `[FREE:400]`, `[P3:200]` | **PASS** |
| **M-10** | Normal | Coalesce with next free block | `{600}`; alloc `P1,P2,P3` (`200` ea); free `P3` then `P2` | 2 blocks: `[P1:200]`, `[FREE:400]` | 2 blocks: `[P1:200]`, `[FREE:400]` | **PASS** |
| **M-11** | Normal | Coalesce both adjacent free blocks | `{1000}`; alloc `P1=200,P2=300,P3=500`; free `P1,P3,P2` | 1 block: `[FREE:1000]`, `extFrag=0` | 1 block: `[FREE:1000]`, `extFrag=0` | **PASS** |
| **M-12** | Failure | Invalid PIDs, non-positive sizes, oversize request | `alloc(0,100), (1,0), (-1,-5), (1,5000); dealloc(0), (-2), (99)` | All return `false` safely | `badAllocRejected=true, badDeallocRejected=true` | **PASS** |
| **M-13** | Edge | Non-positive init sizes skipped & empty memory safe | `init({0,-10,250,-5,150})` then `init({})` | 2 contiguous blocks (`250,150`); empty rejects alloc/dealloc | `step1=OK, step2=OK` | **PASS** |
| **M-14** | Failure | Double deallocation rejected | `{500}`; alloc `P1=200`; `dealloc(1)` twice | 1st=`true`, 2nd=`false` | 1st=`true`, 2nd=`false` | **PASS** |

---

## 2. Week 2 — Deadlock / Resource Allocation Graph (`DeadlockCore`)

Covers RAG construction, single-instance invariants, 3-color DFS cycle detection, exact cycle path display, process termination recovery, resource preemption recovery, multi-cycle verification, and invalid inputs.

| ID | Category | Test Title | Test Input | Expected Output | Actual Output | Status |
|----|----------|------------|------------|-----------------|---------------|--------|
| **D-01** | Normal | Detect classic 2-process deadlock cycle | `R2->P1, R1->P2, P1->R1, P2->R2` | `hasDeadlock=true`, `cycle=P1 -> R1 -> P2 -> R2 -> P1` | `hasDeadlock=true`, `cycle=P1 -> R1 -> P2 -> R2 -> P1` | **PASS** |
| **D-02** | Normal | Detect 3-process deadlock cycle | `P1->R1->P2->R2->P3->R3->P1` | `hasDeadlock=true`, 7-node closed cycle | `hasDeadlock=true`, `cycle=P1 -> R1 -> P2 -> R2 -> P3 -> R3 -> P1` | **PASS** |
| **D-03** | Normal | Safe (acyclic) RAG reports no deadlock | `R1->P1, R2->P2, P2->R1` | `hasDeadlock=false`, `cycle=(none)` | `hasDeadlock=false`, `cycle=(none)` | **PASS** |
| **D-04** | Normal | Recovery via process termination | Classic deadlock; terminate `P1` | `actionApplied=true, deadlockResolved=true, cycle=(none)` | `actionApplied=true, deadlockResolved=true, cycle=(none)` | **PASS** |
| **D-05** | Normal | Recovery via resource preemption | Classic deadlock; preempt `R1` from `P2` | `actionApplied=true, deadlockResolved=true, cycle=(none)` | `actionApplied=true, deadlockResolved=true, cycle=(none)` | **PASS** |
| **D-06** | Edge | Two independent cycles: partial then full recovery | `Cycle(P1,P2) + Cycle(P3,P4)`; terminate `P1`, then preempt `R3` | 1st `resolved=false` (cycle 2 left); 2nd `resolved=true` | 1st `resolved=false` (`P3 -> R3 -> P4 -> R4 -> P3`); 2nd `resolved=true` | **PASS** |
| **D-07** | Edge | Empty RAG reports no deadlock | Empty graph | `hasDeadlock=false`, `cycle=(none)` | `hasDeadlock=false`, `cycle=(none)` | **PASS** |
| **D-08** | Edge | Granting pending request avoids false self-loop | `addRequest(P1,R1)` then `addAllocation(P1,R1)` | `reqEdges=0, allocEdges=1, hasDeadlock=false` | `reqEdges=0, allocEdges=1, hasDeadlock=false` | **PASS** |
| **D-09** | Failure | Rejects self-request & duplicate request edge | `alloc(P1,R1), req(P1,R1), req(P2,R1), req(P2,R1)` | `alloc=true, selfReq=false, req=true, dupReq=false` | `alloc=true, selfReq=false, req=true, dupReq=false` | **PASS** |
| **D-10** | Failure | Single-instance resource double allocation rejected | `alloc(P1,R1)` then `alloc(P2,R1)` | 1st=`true`, 2nd=`false`, `allocEdges=1` | 1st=`true`, 2nd=`false`, `allocEdges=1` | **PASS** |
| **D-11** | Failure | Invalid process/resource IDs rejected | `req(0,1), req(1,-2), alloc(-1,1), alloc(1,0)` | All return `false` | All returned `false` | **PASS** |
| **D-12** | Failure | Invalid termination PID & unallocated preemption rejected | `terminate(0), terminate(99), preempt(0), preempt(3)` | All `actionApplied=false` | `t0=false, t99=false, p0=false, p3=false` | **PASS** |

---

## 3. Interactive CLI Smoke Test Summary

- **Memory Matrix (`Menu Option 2`):**
  - Input: View map → First Fit `P1=212` → Best Fit `P2=150` → Deallocate `P1` → View stats → Exit.
  - Result: **PASS** — displayed formatted block table, layout strip, live splitting, automatic coalescing (`[FREE:600][P2:150][FREE:950]`), stats (`extFrag=600, intFrag=0`), and clean return to main menu.
  - Invalid inputs (`abc`, `99`, `-1`, zero/negative sizes & PIDs, oversized request `9999`, missing PID `777`): **16 / 16 PASS**.
- **Deadlock / RAG (`Menu Option 3`):**
  - Input: Display default classic deadlock → Detect (`P1 -> R1 -> P2 -> R2 -> P1`) → Recover via Termination (`P1`) → Verify SAFE → Load 3-process preset → Recover via Preemption (`R1` from `P2`) → Load multi-cycle preset → Partial recovery (`terminate P1` leaves `P3 -> R3 -> P4 -> R4 -> P3`) → Final recovery (`preempt R3` resolves all cycles) → Invalid inputs (`abc`, `99`) → Exit.
  - Result: **PASS** — exited cleanly with code `0`.

---

## 4. How to Reproduce in a Viva

1. Compile and run `VISION.exe`.
2. Select **`2`** (`Memory Matrix`) and run:
   - `2 → 1 → PID 1, Size 212` (First Fit splits block `500` into `212 + 288`).
   - `2 → 2 → PID 2, Size 150` (Best Fit selects block `200`, splits into `150 + 50`).
   - `3 → PID 1` (frees `P1` and automatically coalesces adjacent free blocks).
3. Select **`3`** (`Logic Paradox / Deadlock & RAG`) and run:
   - `4` (inspect default RAG edges and adjacency list).
   - `5` (run 3-color DFS and display `P1 -> R1 -> P2 -> R2 -> P1`).
   - `6 → 1` (terminate victim `P1` and verify recovery) or `7 → 1` (preempt `R1` and verify recovery).
