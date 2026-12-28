#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

namespace DeadlockCore {

    // Directed edge between a process and a resource in the RAG.
    struct GraphEdge {
        int processId = -1;
        int resourceId = -1;
    };

    // Result of DFS-based deadlock cycle detection.
    struct CycleResult {
        bool hasDeadlock = false;
        std::vector<std::string> cyclePath; // e.g., {"P1", "R1", "P2", "R2", "P1"}
    };

    // Result of a deadlock recovery action (termination or preemption).
    struct RecoveryResult {
        bool actionApplied = false;
        bool deadlockResolved = false;
        std::string method;
        std::string message;
        std::vector<std::string> remainingCycle;
    };

    // Manages a single-instance Resource Allocation Graph (RAG),
    // DFS cycle detection, and deadlock recovery inside namespace DeadlockCore.
    class DeadlockManager {
    private:
        std::set<int> processes;
        std::set<int> resources;
        std::vector<GraphEdge> requestEdges;    // P -> R (process waiting for resource)
        std::vector<GraphEdge> allocationEdges; // R -> P (resource held by process)

        static std::string processNode(int processId);
        static std::string resourceNode(int resourceId);

        std::map<std::string, std::vector<std::string>> buildAdjacencyList() const;
        bool dfsFindCycle(
            const std::string& node,
            const std::map<std::string, std::vector<std::string>>& adj,
            std::map<std::string, int>& color,
            std::vector<std::string>& path,
            std::vector<std::string>& cycleOut
        ) const;

        bool isResourceAllocated(int resourceId, int& ownerProcessId) const;
        bool hasRequestEdge(int processId, int resourceId) const;

    public:
        DeadlockManager() = default;

        // Graph setup and edge management
        void clear();
        bool addRequest(int processId, int resourceId);
        bool addAllocation(int processId, int resourceId);
        void loadClassicDeadlockPreset();
        void loadThreeProcessDeadlockPreset();
        void loadSafePreset();
        void loadMultiCycleDeadlockPreset();

        // DFS cycle detection
        CycleResult detectDeadlock() const;

        // Deadlock recovery (each verifies whether the cycle is resolved)
        RecoveryResult recoverByTermination(int processId);
        RecoveryResult recoverByPreemption(int resourceId);

        // Helpers to pick a victim directly from the current cycle
        int findProcessInCycle(const CycleResult& result) const;
        int findResourceInCycle(const CycleResult& result) const;

        // Visualization
        void displayGraph() const;
        void displayCycleResult(const CycleResult& result) const;

        // Read-only accessors
        const std::vector<GraphEdge>& getRequestEdges() const;
        const std::vector<GraphEdge>& getAllocationEdges() const;
        const std::set<int>& getProcesses() const;
        const std::set<int>& getResources() const;
    };

    void run();

} // namespace DeadlockCore
