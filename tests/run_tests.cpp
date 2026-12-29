#include <iostream>
#include <cmath>
#include <string>
#include <vector>
#include "scheduling.h"
#include "memory.h"
#include "deadlock.h"
#include "sync.h"

bool testSync() {
    int passed = 0;
    int failed = 0;

    // Keep assertions active even in an optimized build.
    auto check = [&](const char* name, bool condition) {
        if (condition) {
            ++passed;
            std::cout << "[PASS] " << name << "\n";
        } else {
            ++failed;
            std::cout << "[FAIL] " << name << "\n";
        }
    };

    constexpr int workers = 4;
    constexpr int operations = 10000;
    constexpr int expected = workers * operations;

    std::cout << "\nNeural Sync tests\n";
    check("Private counters total 40000",
          SyncCore::runPrivateCounters(workers, operations) == expected);

    const int raced = SyncCore::runSharedCounterRace(workers, operations);
    check("Unprotected shared counter loses updates",
          raced > 0 && raced < expected);

    check("Mutex recovers all 40000 operations",
          SyncCore::runMutexCounter(workers, operations) == expected);
    check("Semaphore recovers all 40000 operations",
          SyncCore::runSemaphoreCounter(workers, operations) == expected);

    check("A single worker has no race",
          SyncCore::runSharedCounterRace(1, 100) == 100);
    check("Two workers, one update each: race loses one update",
          SyncCore::runSharedCounterRace(2, 1) == 1);
    check("Two workers, one update each: mutex preserves both",
          SyncCore::runMutexCounter(2, 1) == 2);
    check("Two workers, one update each: semaphore preserves both",
          SyncCore::runSemaphoreCounter(2, 1) == 2);

    std::cout << "Sync summary: " << passed << " passed, "
              << failed << " failed.\n";
    return failed == 0;
}

namespace {
struct Checks {
    int passed = 0;
    int failed = 0;
    void check(const std::string& name, bool ok) {
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
        ok ? ++passed : ++failed;
    }
    bool summary(const char* module) const {
        std::cout << module << " summary: " << passed << " passed, "
                  << failed << " failed.\n";
        return failed == 0;
    }
};

using CpuCore::ScheduleResult;
using CpuCore::GanttSegment;
bool near(double actual, double expected) {
    return std::abs(actual - expected) < 0.005;
}
bool timeline(const ScheduleResult& result, const std::vector<GanttSegment>& expected) {
    if (result.timeline.size() != expected.size()) return false;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto& a = result.timeline[i];
        const auto& e = expected[i];
        if (a.label != e.label || a.startTime != e.startTime ||
            a.endTime != e.endTime || a.isIdle != e.isIdle) return false;
    }
    return true;
}
bool metrics(const ScheduleResult& result, double tat, double wt) {
    return near(result.avgTurnaroundTime, tat) && near(result.avgWaitingTime, wt);
}
bool processMetrics(const ScheduleResult& result, int id, int ct, int tat, int wt) {
    for (const auto& p : result.processes)
        if (p.id == id) return p.arrivalTime + p.turnaroundTime == ct &&
            p.turnaroundTime == tat && p.waitingTime == wt;
    return false;
}
Process p(int id, int at, int bt, int pri = 1) {
    return {id, "P" + std::to_string(id), at, bt, pri};
}
}

bool testCpu() {
    std::cout << "\nCPU scheduling tests\n";
    Checks t;
    const std::vector<Process> preset{p(1,0,4,2), p(2,2,3,1), p(3,9,2,3),
                                      p(4,10,5,2), p(5,12,1,1)};
    const std::vector<GanttSegment> fcfs{{"P1",0,4},{"P2",4,7},{"IDLE",7,9,true},
                                        {"P3",9,11},{"P4",11,16},{"P5",16,17}};
    auto r = CpuCore::runFCFS(preset);
    t.check("CPU 1A FCFS preset", timeline(r,fcfs) && metrics(r,4.4,1.4) &&
        processMetrics(r,1,4,4,0) && processMetrics(r,2,7,5,2) &&
        processMetrics(r,3,11,2,0) && processMetrics(r,4,16,6,1) && processMetrics(r,5,17,5,4));
    r = CpuCore::runFCFS({p(1,6,2),p(2,1,3)});
    t.check("CPU 1B initial and intermediate idle", timeline(r,{{"IDLE",0,1,true},
        {"P2",1,4},{"IDLE",4,6,true},{"P1",6,8}}) && metrics(r,2.5,0) &&
        processMetrics(r,1,8,2,0) && processMetrics(r,2,4,3,0));
    r = CpuCore::runSJF({p(1,0,7),p(2,2,4),p(3,4,1)});
    t.check("CPU 2A SJF reordering", timeline(r,{{"P1",0,7},{"P3",7,8},{"P2",8,12}}) &&
        metrics(r,7,3) && processMetrics(r,1,7,7,0) && processMetrics(r,2,12,10,6) &&
        processMetrics(r,3,8,4,3));
    r = CpuCore::runSJF({p(1,2,3),p(2,0,5),p(3,1,3)});
    t.check("CPU 2B SJF equal bursts", timeline(r,{{"P2",0,5},{"P3",5,8},{"P1",8,11}}) &&
        metrics(r,7,10.0/3));
    r = CpuCore::runPriority(preset);
    t.check("CPU 3A priority preset", timeline(r,fcfs) && metrics(r,4.4,1.4));
    r = CpuCore::runPriority({p(1,0,6,3),p(2,1,2,1),p(3,2,4,2)});
    t.check("CPU 3B non-preemptive priority", timeline(r,{{"P1",0,6},{"P2",6,8},{"P3",8,12}}) &&
        metrics(r,23.0/3,11.0/3) && processMetrics(r,1,6,6,0) &&
        processMetrics(r,2,8,7,5) && processMetrics(r,3,12,10,6));
    r = CpuCore::runRoundRobin(preset,2);
    t.check("CPU 4A round robin quantum 2", timeline(r,{{"P1",0,2},{"P2",2,4},
        {"P1",4,6},{"P2",6,7},{"IDLE",7,9,true},{"P3",9,11},{"P4",11,13},
        {"P5",13,14},{"P4",14,16},{"P4",16,17}}) && metrics(r,4.4,1.4) &&
        processMetrics(r,1,6,6,2) && processMetrics(r,2,7,5,2) &&
        processMetrics(r,3,11,2,0) && processMetrics(r,4,17,7,2) && processMetrics(r,5,14,2,1));
    return t.summary("CPU");
}

bool testMemory() {
    std::cout << "\nMemory allocation tests\n";
    Checks t;
    using MemoryCore::MemoryManager;
    MemoryManager m;
    auto f = m.calculateFragmentation();
    t.check("M-01 default memory", m.getBlocks().size()==5 && f.totalMemory==1700 &&
        f.largestFreeBlock==600 && f.externalFragmentation==1100 && f.internalFragmentation==0);
    auto strategy = [&](auto allocate, bool fourth, int allocated, int free, int largest, int external) {
        m.initializeDefaultMemory();
        bool a = (m.*allocate)(1,212), b = (m.*allocate)(2,417),
             c = (m.*allocate)(3,112), d = (m.*allocate)(4,426);
        auto s = m.calculateFragmentation();
        return a && b && c && d==fourth && s.allocatedMemory==allocated &&
               s.freeMemory==free && s.largestFreeBlock==largest &&
               s.externalFragmentation==external && s.internalFragmentation==0;
    };
    t.check("M-02 first fit splitting", strategy(&MemoryManager::allocateFirstFit,false,741,959,300,659));
    t.check("M-03 best fit splitting", strategy(&MemoryManager::allocateBestFit,true,1167,533,174,359));
    t.check("M-04 worst fit splitting", strategy(&MemoryManager::allocateWorstFit,false,741,959,300,659));
    m.initializeMemory({500,200,300});
    bool a = m.allocateBestFit(1,200);
    t.check("M-05 exact fit", a && m.getBlocks().size()==3 &&
        m.getBlocks()[1].processId==1 && m.getBlocks()[1].startAddress==500 && m.getBlocks()[1].size==200);
    m.initializeMemory({100}); a=m.allocateFirstFit(1,1);
    t.check("M-06 one-unit split", a && m.getBlocks().size()==2 && m.getBlocks()[0].size==1 &&
        m.getBlocks()[0].processId==1 && m.getBlocks()[1].size==99 && m.getBlocks()[1].startAddress==1);
    m.initializeMemory({1000}); a=m.allocateFirstFit(1,400) && m.allocateFirstFit(2,600);
    f=m.calculateFragmentation();
    t.check("M-07 full memory", a && f.allocatedMemory==1000 && f.freeMemory==0 &&
        f.externalFragmentation==0 && f.internalFragmentation==0);
    auto three = [&] { m.initializeMemory({600}); return m.allocateFirstFit(1,200) &&
        m.allocateFirstFit(2,200) && m.allocateFirstFit(3,200); };
    a=three() && m.deallocate(1) && m.deallocate(3) && !m.allocateFirstFit(4,300);
    f=m.calculateFragmentation();
    t.check("M-08 fragmented memory rejects request", a && f.freeMemory==400 &&
        f.largestFreeBlock==200 && f.externalFragmentation==200);
    a=three() && m.deallocate(1) && m.deallocate(2);
    t.check("M-09 previous coalesce", a && m.getBlocks().size()==2 &&
        !m.getBlocks()[0].isAllocated && m.getBlocks()[0].size==400 && m.getBlocks()[1].processId==3);
    a=three() && m.deallocate(3) && m.deallocate(2);
    t.check("M-10 next coalesce", a && m.getBlocks().size()==2 &&
        m.getBlocks()[0].processId==1 && !m.getBlocks()[1].isAllocated && m.getBlocks()[1].size==400);
    m.initializeMemory({1000}); a=m.allocateFirstFit(1,200) && m.allocateFirstFit(2,300) &&
        m.allocateFirstFit(3,500) && m.deallocate(1) && m.deallocate(3) && m.deallocate(2);
    t.check("M-11 both-side coalesce", a && m.getBlocks().size()==1 &&
        !m.getBlocks()[0].isAllocated && m.getBlocks()[0].size==1000 && m.calculateExternalFragmentation()==0);
    m.initializeDefaultMemory();
    t.check("M-12 invalid allocation/deallocation", !m.allocateFirstFit(0,100) &&
        !m.allocateFirstFit(1,0) && !m.allocateFirstFit(-1,-5) && !m.allocateFirstFit(1,5000) &&
        !m.deallocate(0) && !m.deallocate(-2) && !m.deallocate(99));
    m.initializeMemory({0,-10,250,-5,150});
    a=m.getBlocks().size()==2 && m.getBlocks()[0].size==250 &&
        m.getBlocks()[1].size==150 && m.getBlocks()[1].startAddress==250;
    m.initializeMemory({});
    t.check("M-13 invalid init sizes and empty", a && m.getBlocks().empty() &&
        !m.allocateFirstFit(1,1) && !m.deallocate(1));
    m.initializeMemory({500});
    t.check("M-14 double deallocation", m.allocateFirstFit(1,200) && m.deallocate(1) && !m.deallocate(1));
    return t.summary("Memory");
}

bool testDeadlock() {
    std::cout << "\nDeadlock tests\n";
    Checks t;
    using DeadlockCore::DeadlockManager;
    DeadlockManager d;
    d.loadClassicDeadlockPreset();
    auto c=d.detectDeadlock();
    t.check("D-01 classic cycle", c.hasDeadlock &&
        c.cyclePath==std::vector<std::string>{"P1","R1","P2","R2","P1"});
    d.loadThreeProcessDeadlockPreset(); c=d.detectDeadlock();
    t.check("D-02 three-process cycle", c.hasDeadlock &&
        c.cyclePath==std::vector<std::string>{"P1","R1","P2","R2","P3","R3","P1"});
    d.loadSafePreset(); c=d.detectDeadlock();
    t.check("D-03 acyclic RAG", !c.hasDeadlock && c.cyclePath.empty());
    d.loadClassicDeadlockPreset(); auto r=d.recoverByTermination(1);
    t.check("D-04 termination recovery", r.actionApplied && r.deadlockResolved && !d.detectDeadlock().hasDeadlock);
    d.loadClassicDeadlockPreset(); r=d.recoverByPreemption(1);
    t.check("D-05 preemption recovery", r.actionApplied && r.deadlockResolved && !d.detectDeadlock().hasDeadlock);
    d.loadMultiCycleDeadlockPreset(); r=d.recoverByTermination(1);
    bool partial=r.actionApplied && !r.deadlockResolved && d.detectDeadlock().hasDeadlock;
    r=d.recoverByPreemption(3);
    t.check("D-06 partial then full recovery", partial && r.actionApplied && r.deadlockResolved && !d.detectDeadlock().hasDeadlock);
    d.clear(); c=d.detectDeadlock();
    t.check("D-07 empty graph", !c.hasDeadlock && c.cyclePath.empty());
    t.check("D-08 granting request", d.addRequest(1,1) && d.addAllocation(1,1) &&
        d.getRequestEdges().empty() && d.getAllocationEdges().size()==1 && !d.detectDeadlock().hasDeadlock);
    d.clear();
    t.check("D-09 duplicate and self requests", d.addAllocation(1,1) && !d.addRequest(1,1) &&
        d.addRequest(2,1) && !d.addRequest(2,1));
    d.clear();
    t.check("D-10 double allocation", d.addAllocation(1,1) && !d.addAllocation(2,1) &&
        d.getAllocationEdges().size()==1);
    d.clear();
    t.check("D-11 invalid IDs", !d.addRequest(0,1) && !d.addRequest(1,-2) &&
        !d.addAllocation(-1,1) && !d.addAllocation(1,0));
    d.loadClassicDeadlockPreset();
    t.check("D-12 invalid recovery", !d.recoverByTermination(0).actionApplied &&
        !d.recoverByTermination(99).actionApplied && !d.recoverByPreemption(0).actionApplied &&
        !d.recoverByPreemption(3).actionApplied);
    return t.summary("Deadlock");
}

int main() {
    std::cout << "VISION.exe Test Suite\n";
    const bool syncPassed = testSync();
    const bool cpuPassed = testCpu();
    const bool memoryPassed = testMemory();
    const bool deadlockPassed = testDeadlock();
    const bool allPassed = syncPassed && cpuPassed && memoryPassed && deadlockPassed;
    std::cout << "\nOverall: " << (allPassed ? "PASS" : "FAIL") << '\n';
    return allPassed ? 0 : 1;
}
