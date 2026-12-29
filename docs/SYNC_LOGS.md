# Neural Sync and integrated verification logs

**Author:** Ibrahim Zahid (F2024-0550)  
**Date:** 28 December 2026  
**Environment:** Linux, GCC 14.2.0, C++20, pthread; baseline upstream main `1fd6eb5`.

## Synchronization demonstration

Actual output from the full simulator run (ANSI color codes removed). Four workers each perform 10,000 increments. The race result can differ between executions; the synchronized results are exact.

```text
BASELINE - PRIVATE COUNTERS
Expected operations: 40000
Completed operations: 40000
Lost operations: 0
[OK] All updates recorded.
Separate reads and writes can overwrite another worker's update.

UNPROTECTED SHARED COUNTER
Expected operations: 40000
Completed operations: 39997
Lost operations: 3
[ALERT] Lost updates detected.
The mutex locks the complete increment operation.

MUTEX RECOVERY
Expected operations: 40000
Completed operations: 40000
Lost operations: 0
[OK] All updates recorded.
A one-permit semaphore allows one worker into the critical section.

SEMAPHORE RECOVERY
Expected operations: 40000
Completed operations: 40000
Lost operations: 0
[OK] All updates recorded.
```

The unprotected example uses separate atomic loads and stores with a barrier to make initial overlapping updates reproducible; it is a logical lost-update race rather than an undefined-behavior C++ data race. A mutex or one-permit semaphore protects the entire increment.

## Integrated test runner output

```text
VISION.exe Test Suite

Neural Sync tests
[PASS] Private counters total 40000
[PASS] Unprotected shared counter loses updates
[PASS] Mutex recovers all 40000 operations
[PASS] Semaphore recovers all 40000 operations
[PASS] A single worker has no race
[PASS] Two workers, one update each: race loses one update
[PASS] Two workers, one update each: mutex preserves both
[PASS] Two workers, one update each: semaphore preserves both
Sync summary: 8 passed, 0 failed.

CPU scheduling tests
[PASS] CPU 1A FCFS preset
[PASS] CPU 1B initial and intermediate idle
[PASS] CPU 2A SJF reordering
[PASS] CPU 2B SJF equal bursts
[PASS] CPU 3A priority preset
[PASS] CPU 3B non-preemptive priority
[PASS] CPU 4A round robin quantum 2
CPU summary: 7 passed, 0 failed.

Memory allocation tests
[PASS] M-01 default memory
[PASS] M-02 first fit splitting
[PASS] M-03 best fit splitting
[PASS] M-04 worst fit splitting
[PASS] M-05 exact fit
[PASS] M-06 one-unit split
[PASS] M-07 full memory
[PASS] M-08 fragmented memory rejects request
[PASS] M-09 previous coalesce
[PASS] M-10 next coalesce
[PASS] M-11 both-side coalesce
[PASS] M-12 invalid allocation/deallocation
[PASS] M-13 invalid init sizes and empty
[PASS] M-14 double deallocation
Memory summary: 14 passed, 0 failed.

Deadlock tests
[PASS] D-01 classic cycle
[PASS] D-02 three-process cycle
[PASS] D-03 acyclic RAG
[PASS] D-04 termination recovery
[PASS] D-05 preemption recovery
[PASS] D-06 partial then full recovery
[PASS] D-07 empty graph
[PASS] D-08 granting request
[PASS] D-09 duplicate and self requests
[PASS] D-10 double allocation
[PASS] D-11 invalid IDs
[PASS] D-12 invalid recovery
Deadlock summary: 12 passed, 0 failed.

Overall: PASS
```

## Integrated simulator smoke run

Input sequence: CPU FCFS preset; memory First Fit PID 1 size 212 and map; classic deadlock detect and automatic process termination; synchronization compare all modes; back to main and exit. The simulator reached 100% integrity and exited with code 0. This was a pre-merge run; the team should repeat it after the final PR is merged.
