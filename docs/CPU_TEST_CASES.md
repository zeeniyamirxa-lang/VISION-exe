# VISION.exe — CPU Scheduling Test Cases (`CpuCore`)

**Module:** `include/scheduling.h` / `src/scheduling.cpp` (`namespace CpuCore`)  
**Author:** Zeeniya  
**Purpose:** Verified test cases (inputs, expected vs. actual Gantt timelines, `CT`, `TAT`, `WT`, and averages) for **FCFS**, **SJF (Non-Preemptive)**, **Priority Scheduling (Non-Preemptive)**, and **Round Robin**—ready for integration into `tests/run_tests.cpp`.

---

## Preset Sample Set (`P1`–`P5`) Reference

| PID | Name | Priority | Arrival Time (`AT`) | Burst Time (`BT`) |
| :-: | :--- | :-: | :-: | :-: |
| 1 | `P1` | 2 | 0 | 4 |
| 2 | `P2` | 1 | 2 | 3 |
| 3 | `P3` | 3 | 9 | 2 |
| 4 | `P4` | 2 | 10 | 5 |
| 5 | `P5` | 1 | 12 | 1 |

---

## 1. FCFS (`CpuCore::runFCFS`)

### Case 1A — Preset Sample Set (with CPU `IDLE` Gap)
- **Input:** Preset `P1`–`P5`
- **Expected & Actual Gantt Timeline:**  
  `P1 [0–4] -> P2 [4–7] -> IDLE [7–9] -> P3 [9–11] -> P4 [11–16] -> P5 [16–17]`
- **Expected & Actual Metrics:**

| PID | `AT` | `BT` | `CT` | `TAT` | `WT` |
| :-: | :-: | :-: | :-: | :-: | :-: |
| 1 (`P1`) | 0 | 4 | 4 | 4 | 0 |
| 2 (`P2`) | 2 | 3 | 7 | 5 | 2 |
| 3 (`P3`) | 9 | 2 | 11 | 2 | 0 |
| 4 (`P4`) | 10 | 5 | 16 | 6 | 1 |
| 5 (`P5`) | 12 | 1 | 17 | 5 | 4 |

- **Average Turnaround Time:** `4.40` (expected `4.40`) — **PASS**
- **Average Waiting Time:** `1.40` (expected `1.40`) — **PASS**

### Case 1B — Out-of-Order Arrivals & Initial `IDLE` Gap
- **Input:** `P1(AT=6, BT=2)`, `P2(AT=1, BT=3)`
- **Expected & Actual Gantt Timeline:** `IDLE [0–1] -> P2 [1–4] -> IDLE [4–6] -> P1 [6–8]`
- **Metrics:** `P2(CT=4, TAT=3, WT=0)`, `P1(CT=8, TAT=2, WT=0)`
- **Averages:** Avg TAT = `2.50`, Avg WT = `0.00` — **PASS**

---

## 2. Non-Preemptive SJF (`CpuCore::runSJF`)

### Case 2A — Shortest Job Reordering
- **Input:** `P1(AT=0, BT=7)`, `P2(AT=2, BT=4)`, `P3(AT=4, BT=1)`
- **Expected & Actual Gantt Timeline:**  
  `P1 [0–7] -> P3 [7–8] -> P2 [8–12]` *(at `t=7`, `P3` has shorter burst `1 < 4` so it runs before `P2`)*
- **Expected & Actual Metrics:**

| PID | `AT` | `BT` | `CT` | `TAT` | `WT` |
| :-: | :-: | :-: | :-: | :-: | :-: |
| 1 (`P1`) | 0 | 7 | 7 | 7 | 0 |
| 2 (`P2`) | 2 | 4 | 12 | 10 | 6 |
| 3 (`P3`) | 4 | 1 | 8 | 4 | 3 |

- **Average Turnaround Time:** `7.00` (expected `7.00`) — **PASS**
- **Average Waiting Time:** `3.00` (expected `3.00`) — **PASS**

### Case 2B — Equal Burst Tie-Breaking (`AT` then `PID`)
- **Input:** `P1(AT=2, BT=3)`, `P2(AT=0, BT=5)`, `P3(AT=1, BT=3)`
- **Expected & Actual Gantt Timeline:** `P2 [0–5] -> P3 [5–8] -> P1 [8–11]`
- **Averages:** Avg TAT = `7.00`, Avg WT = `3.33` — **PASS**

---

## 3. Non-Preemptive Priority Scheduling (`CpuCore::runPriority`)

> Convention: Lower `priority` number = higher priority (`1` beats `2`).

### Case 3A — Preset Sample Set
- **Input:** Preset `P1`–`P5`
- **Expected & Actual Gantt Timeline:**  
  `P1 [0–4] -> P2 [4–7] -> IDLE [7–9] -> P3 [9–11] -> P4 [11–16] -> P5 [16–17]`
- **Averages:** Avg TAT = `4.40`, Avg WT = `1.40` — **PASS**

### Case 3B — Priority Reordering (High Priority Arriving Mid-Burst)
- **Input:** `P1(AT=0, BT=6, PRI=3)`, `P2(AT=1, BT=2, PRI=1)`, `P3(AT=2, BT=4, PRI=2)`
- **Expected Gantt Timeline:** `P1 [0–6] -> P2 [6–8] -> P3 [8–12]`
- **Metrics:** `P1(CT=6, TAT=6, WT=0)`, `P2(CT=8, TAT=7, WT=5)`, `P3(CT=12, TAT=10, WT=6)`
- **Averages:** Avg TAT = `7.67`, Avg WT = `3.67` — **PASS**

---

## 4. Round Robin (`CpuCore::runRoundRobin`)

### Case 4A — Preset Sample Set (`Time Quantum = 2`)
- **Input:** Preset `P1`–`P5`, `timeQuantum = 2`
- **Expected & Actual Gantt Timeline:**  
  `P1 [0–2] -> P2 [2–4] -> P1 [4–6] -> P2 [6–7] -> IDLE [7–9] -> P3 [9–11] -> P4 [11–13] -> P5 [13–14] -> P4 [14–16] -> P4 [16–17]`
- **Expected & Actual Metrics:**

| PID | `PRI` | `AT` | `BT` | `CT` | `TAT` | `WT` |
| :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| 1 (`P1`) | 2 | 0 | 4 | 6 | 6 | 2 |
| 2 (`P2`) | 1 | 2 | 3 | 7 | 5 | 2 |
| 3 (`P3`) | 3 | 9 | 2 | 11 | 2 | 0 |
| 4 (`P4`) | 2 | 10 | 5 | 17 | 7 | 2 |
| 5 (`P5`) | 1 | 12 | 1 | 14 | 2 | 1 |

- **Average Turnaround Time:** `4.40` (expected `4.40`) — **PASS**
- **Average Waiting Time:** `1.40` (expected `1.40`) — **PASS**

---

## Suggested Assertions for `tests/run_tests.cpp` (`testCpu()`)

```cpp
// 1. FCFS preset: Avg TAT == 4.40, Avg WT == 1.40, timeline has 6 segments (includes IDLE 7->9)
// 2. SJF reordering ({0,7}, {2,4}, {4,1}): Avg TAT == 7.00, Avg WT == 3.00, timeline == [P1, P3, P2]
// 3. Priority ({0,6,3}, {1,2,1}, {2,4,2}): timeline == [P1, P2, P3]
// 4. Round Robin preset (q = 2): P1 CT=6, P2 CT=7, P3 CT=11, P4 CT=17, P5 CT=14
```
