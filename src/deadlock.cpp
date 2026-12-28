#include <algorithm>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <vector>
#include "deadlock.h"
#include "ui_theme.h"

namespace DeadlockCore {

    namespace {
        // Reads a valid integer from std::cin. Returns false on EOF.
        bool readInt(const std::string& prompt, int& outValue) {
            while (true) {
                std::cout << prompt;
                if (std::cin >> outValue) {
                    return true;
                }
                if (std::cin.eof()) {
                    return false;
                }
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << UI::RED << "Invalid input. Please enter an integer.\n"
                          << UI::RESET;
            }
        }

        // Formats a cycle path like: P1 -> R1 -> P2 -> R2 -> P1
        std::string formatCyclePath(const std::vector<std::string>& cyclePath) {
            std::string formatted;
            for (std::size_t i = 0; i < cyclePath.size(); ++i) {
                if (i > 0) {
                    formatted += " -> ";
                }
                formatted += cyclePath[i];
            }
            return formatted;
        }
    } // namespace

    std::string DeadlockManager::processNode(int processId) {
        return "P" + std::to_string(processId);
    }

    std::string DeadlockManager::resourceNode(int resourceId) {
        return "R" + std::to_string(resourceId);
    }

    bool DeadlockManager::isResourceAllocated(int resourceId, int& ownerProcessId) const {
        for (const GraphEdge& edge : allocationEdges) {
            if (edge.resourceId == resourceId) {
                ownerProcessId = edge.processId;
                return true;
            }
        }
        ownerProcessId = -1;
        return false;
    }

    bool DeadlockManager::hasRequestEdge(int processId, int resourceId) const {
        for (const GraphEdge& edge : requestEdges) {
            if (edge.processId == processId && edge.resourceId == resourceId) {
                return true;
            }
        }
        return false;
    }

    void DeadlockManager::clear() {
        processes.clear();
        resources.clear();
        requestEdges.clear();
        allocationEdges.clear();
    }

    bool DeadlockManager::addRequest(int processId, int resourceId) {
        if (processId <= 0 || resourceId <= 0) {
            return false;
        }

        int owner = -1;
        if (isResourceAllocated(resourceId, owner) && owner == processId) {
            // A process cannot request a resource it already holds.
            return false;
        }

        if (hasRequestEdge(processId, resourceId)) {
            return false;
        }

        processes.insert(processId);
        resources.insert(resourceId);
        requestEdges.push_back(GraphEdge{processId, resourceId});
        return true;
    }

    bool DeadlockManager::addAllocation(int processId, int resourceId) {
        if (processId <= 0 || resourceId <= 0) {
            return false;
        }

        int owner = -1;
        if (isResourceAllocated(resourceId, owner)) {
            // Single-instance RAG: each resource can belong to only one process.
            return false;
        }

        // If this process was previously waiting for this resource, convert the
        // request edge into an allocation edge so no false self-loop is formed.
        requestEdges.erase(
            std::remove_if(
                requestEdges.begin(),
                requestEdges.end(),
                [processId, resourceId](const GraphEdge& edge) {
                    return edge.processId == processId && edge.resourceId == resourceId;
                }
            ),
            requestEdges.end()
        );

        processes.insert(processId);
        resources.insert(resourceId);
        allocationEdges.push_back(GraphEdge{processId, resourceId});
        return true;
    }

    void DeadlockManager::loadClassicDeadlockPreset() {
        clear();
        // P1 holds R2 and waits for R1; P2 holds R1 and waits for R2.
        addAllocation(1, 2);
        addAllocation(2, 1);
        addRequest(1, 1);
        addRequest(2, 2);
    }

    void DeadlockManager::loadThreeProcessDeadlockPreset() {
        clear();
        // P1 -> R1 -> P2 -> R2 -> P3 -> R3 -> P1
        addAllocation(1, 3);
        addAllocation(2, 1);
        addAllocation(3, 2);
        addRequest(1, 1);
        addRequest(2, 2);
        addRequest(3, 3);
    }

    void DeadlockManager::loadSafePreset() {
        clear();
        // P1 holds R1, P2 holds R2 and waits for R1 (acyclic: P2 -> R1 -> P1).
        addAllocation(1, 1);
        addAllocation(2, 2);
        addRequest(2, 1);
    }

    void DeadlockManager::loadMultiCycleDeadlockPreset() {
        clear();
        // Cycle 1: P1 -> R1 -> P2 -> R2 -> P1
        addAllocation(1, 2);
        addAllocation(2, 1);
        addRequest(1, 1);
        addRequest(2, 2);
        // Cycle 2: P3 -> R3 -> P4 -> R4 -> P3
        addAllocation(3, 4);
        addAllocation(4, 3);
        addRequest(3, 3);
        addRequest(4, 4);
    }

    std::map<std::string, std::vector<std::string>> DeadlockManager::buildAdjacencyList() const {
        std::map<std::string, std::vector<std::string>> adj;

        for (int pid : processes) {
            adj[processNode(pid)];
        }
        for (int rid : resources) {
            adj[resourceNode(rid)];
        }

        // Request edge: Process -> Resource
        for (const GraphEdge& edge : requestEdges) {
            adj[processNode(edge.processId)].push_back(resourceNode(edge.resourceId));
        }

        // Allocation edge: Resource -> Process
        for (const GraphEdge& edge : allocationEdges) {
            adj[resourceNode(edge.resourceId)].push_back(processNode(edge.processId));
        }

        return adj;
    }

    bool DeadlockManager::dfsFindCycle(
        const std::string& node,
        const std::map<std::string, std::vector<std::string>>& adj,
        std::map<std::string, int>& color,
        std::vector<std::string>& path,
        std::vector<std::string>& cycleOut
    ) const {
        // 0 = UNVISITED (white), 1 = VISITING (gray), 2 = VISITED (black)
        color[node] = 1;
        path.push_back(node);

        const auto it = adj.find(node);
        if (it != adj.end()) {
            for (const std::string& neighbor : it->second) {
                const int state = color[neighbor];
                if (state == 0) {
                    if (dfsFindCycle(neighbor, adj, color, path, cycleOut)) {
                        return true;
                    }
                } else if (state == 1) {
                    // Back-edge to a node currently on the recursion stack -> cycle found.
                    const auto startIt = std::find(path.begin(), path.end(), neighbor);
                    cycleOut.assign(startIt, path.end());
                    cycleOut.push_back(neighbor);
                    return true;
                }
            }
        }

        path.pop_back();
        color[node] = 2;
        return false;
    }

    CycleResult DeadlockManager::detectDeadlock() const {
        CycleResult result;
        const std::map<std::string, std::vector<std::string>> adj = buildAdjacencyList();

        std::map<std::string, int> color;
        for (const auto& entry : adj) {
            color[entry.first] = 0;
        }

        std::vector<std::string> path;
        for (const auto& entry : adj) {
            if (color[entry.first] == 0) {
                if (dfsFindCycle(entry.first, adj, color, path, result.cyclePath)) {
                    result.hasDeadlock = true;
                    return result;
                }
            }
        }

        return result;
    }

    RecoveryResult DeadlockManager::recoverByTermination(int processId) {
        RecoveryResult result;
        result.method = "Process Termination";

        if (processId <= 0 || processes.find(processId) == processes.end()) {
            result.message = "Process P" + std::to_string(processId) +
                             " does not exist in the RAG.";
            return result;
        }

        // Release all resources held by the terminated process.
        allocationEdges.erase(
            std::remove_if(
                allocationEdges.begin(),
                allocationEdges.end(),
                [processId](const GraphEdge& edge) {
                    return edge.processId == processId;
                }
            ),
            allocationEdges.end()
        );

        // Remove all pending resource requests from the terminated process.
        requestEdges.erase(
            std::remove_if(
                requestEdges.begin(),
                requestEdges.end(),
                [processId](const GraphEdge& edge) {
                    return edge.processId == processId;
                }
            ),
            requestEdges.end()
        );

        processes.erase(processId);
        result.actionApplied = true;

        // Re-run DFS to verify whether the deadlock cycle has been removed.
        const CycleResult check = detectDeadlock();
        result.deadlockResolved = !check.hasDeadlock;
        result.remainingCycle = check.cyclePath;

        if (result.deadlockResolved) {
            result.message = "Terminated P" + std::to_string(processId) +
                             " and released its resources. Deadlock RESOLVED (no cycle remains).";
        } else {
            result.message = "Terminated P" + std::to_string(processId) +
                             ", but another deadlock cycle still remains: " +
                             formatCyclePath(check.cyclePath);
        }

        return result;
    }

    RecoveryResult DeadlockManager::recoverByPreemption(int resourceId) {
        RecoveryResult result;
        result.method = "Resource Preemption";

        int ownerProcessId = -1;
        if (resourceId <= 0 || !isResourceAllocated(resourceId, ownerProcessId)) {
            result.message = "Resource R" + std::to_string(resourceId) +
                             " is not currently allocated to any process.";
            return result;
        }

        // Remove the allocation edge R -> P (preempt resource from its holder).
        allocationEdges.erase(
            std::remove_if(
                allocationEdges.begin(),
                allocationEdges.end(),
                [resourceId](const GraphEdge& edge) {
                    return edge.resourceId == resourceId;
                }
            ),
            allocationEdges.end()
        );

        // Rolled-back process now waits for the preempted resource again.
        // Because R has no outgoing allocation edge, it cannot stay in any cycle.
        if (!hasRequestEdge(ownerProcessId, resourceId)) {
            requestEdges.push_back(GraphEdge{ownerProcessId, resourceId});
        }

        result.actionApplied = true;

        // Re-run DFS to verify whether the deadlock cycle has been removed.
        const CycleResult check = detectDeadlock();
        result.deadlockResolved = !check.hasDeadlock;
        result.remainingCycle = check.cyclePath;

        if (result.deadlockResolved) {
            result.message = "Preempted R" + std::to_string(resourceId) +
                             " from P" + std::to_string(ownerProcessId) +
                             ". Deadlock RESOLVED (no cycle remains).";
        } else {
            result.message = "Preempted R" + std::to_string(resourceId) +
                             " from P" + std::to_string(ownerProcessId) +
                             ", but another deadlock cycle still remains: " +
                             formatCyclePath(check.cyclePath);
        }

        return result;
    }

    int DeadlockManager::findProcessInCycle(const CycleResult& result) const {
        if (!result.hasDeadlock) {
            return -1;
        }
        for (const std::string& node : result.cyclePath) {
            if (!node.empty() && node[0] == 'P') {
                return std::stoi(node.substr(1));
            }
        }
        return -1;
    }

    int DeadlockManager::findResourceInCycle(const CycleResult& result) const {
        if (!result.hasDeadlock) {
            return -1;
        }
        for (const std::string& node : result.cyclePath) {
            if (!node.empty() && node[0] == 'R') {
                return std::stoi(node.substr(1));
            }
        }
        return -1;
    }

    void DeadlockManager::displayGraph() const {
        if (processes.empty() && resources.empty()) {
            std::cout << UI::YELLOW << "\n[INFO] Resource Allocation Graph is empty.\n\n"
                      << UI::RESET;
            return;
        }

        std::cout << UI::CYAN << UI::BOLD << "\n=== RESOURCE ALLOCATION GRAPH (RAG) ===\n"
                  << UI::RESET;

        std::cout << "Processes: ";
        for (int pid : processes) {
            std::cout << "P" << pid << " ";
        }
        std::cout << "\nResources: ";
        for (int rid : resources) {
            std::cout << "R" << rid << " ";
        }
        std::cout << "\n";

        std::cout << UI::BOLD << "\nAllocation Edges (Resource -> Process):\n" << UI::RESET;
        if (allocationEdges.empty()) {
            std::cout << "  (none)\n";
        } else {
            for (const GraphEdge& edge : allocationEdges) {
                std::cout << "  " << UI::GREEN << "R" << edge.resourceId
                          << " -> P" << edge.processId << UI::RESET
                          << "  (P" << edge.processId << " holds R" << edge.resourceId << ")\n";
            }
        }

        std::cout << UI::BOLD << "\nRequest Edges (Process -> Resource):\n" << UI::RESET;
        if (requestEdges.empty()) {
            std::cout << "  (none)\n";
        } else {
            for (const GraphEdge& edge : requestEdges) {
                std::cout << "  " << UI::YELLOW << "P" << edge.processId
                          << " -> R" << edge.resourceId << UI::RESET
                          << "  (P" << edge.processId << " waits for R" << edge.resourceId << ")\n";
            }
        }

        std::cout << UI::BOLD << "\nAdjacency List:\n" << UI::RESET;
        const std::map<std::string, std::vector<std::string>> adj = buildAdjacencyList();
        for (const auto& entry : adj) {
            std::cout << "  " << entry.first << " : ";
            if (entry.second.empty()) {
                std::cout << "(no outgoing edges)";
            } else {
                for (std::size_t i = 0; i < entry.second.size(); ++i) {
                    if (i > 0) {
                        std::cout << ", ";
                    }
                    std::cout << entry.second[i];
                }
            }
            std::cout << "\n";
        }
        std::cout << "\n";
    }

    void DeadlockManager::displayCycleResult(const CycleResult& result) const {
        if (result.hasDeadlock) {
            std::cout << UI::RED << UI::BOLD << "\n[DEADLOCK DETECTED]\n" << UI::RESET;
            std::cout << UI::RED << "Cycle Path: " << formatCyclePath(result.cyclePath)
                      << UI::RESET << "\n\n";
        } else {
            std::cout << UI::GREEN << UI::BOLD << "\n[SAFE STATE]\n" << UI::RESET;
            std::cout << UI::GREEN << "No deadlock cycle detected in the RAG.\n\n"
                      << UI::RESET;
        }
    }

    const std::vector<GraphEdge>& DeadlockManager::getRequestEdges() const {
        return requestEdges;
    }

    const std::vector<GraphEdge>& DeadlockManager::getAllocationEdges() const {
        return allocationEdges;
    }

    const std::set<int>& DeadlockManager::getProcesses() const {
        return processes;
    }

    const std::set<int>& DeadlockManager::getResources() const {
        return resources;
    }

    void run() {
        UI::printModuleHeader(
            "LOGIC PARADOX // DEADLOCK & RAG",
            "Resource Allocation Graph active. Ready to detect and resolve deadlocks."
        );

        DeadlockManager manager;
        manager.loadClassicDeadlockPreset();
        int choice = -1;

        while (choice != 0) {
            std::cout << UI::BOLD << "=== Deadlock / RAG Menu ===\n" << UI::RESET
                      << "1. Load Sample Scenario\n"
                      << "2. Add Process Request Edge (P -> R)\n"
                      << "3. Add Resource Allocation Edge (R -> P)\n"
                      << "4. Display Resource Allocation Graph\n"
                      << "5. Detect Deadlock (DFS Cycle Detection)\n"
                      << "6. Recover via Process Termination\n"
                      << "7. Recover via Resource Preemption\n"
                      << "8. Clear / Reset Graph\n"
                      << "0. Return to Main Menu\n";

            if (!readInt("\nSelect option: ", choice)) {
                std::cout << "\n";
                break;
            }

            switch (choice) {
                case 1: {
                    int preset = 0;
                    std::cout << "\nSample Scenarios:\n"
                              << "1. Classic 2-Process Deadlock (P1 <-> P2)\n"
                              << "2. 3-Process Deadlock Cycle (P1 -> P2 -> P3 -> P1)\n"
                              << "3. Safe Graph (No Deadlock)\n"
                              << "4. Two Separate Deadlock Cycles\n";

                    if (!readInt("Select scenario (1-4): ", preset)) {
                        choice = 0;
                        break;
                    }

                    if (preset == 1) {
                        manager.loadClassicDeadlockPreset();
                        std::cout << UI::GREEN << "Loaded classic 2-process deadlock.\n" << UI::RESET;
                        manager.displayGraph();
                    } else if (preset == 2) {
                        manager.loadThreeProcessDeadlockPreset();
                        std::cout << UI::GREEN << "Loaded 3-process deadlock cycle.\n" << UI::RESET;
                        manager.displayGraph();
                    } else if (preset == 3) {
                        manager.loadSafePreset();
                        std::cout << UI::GREEN << "Loaded safe (acyclic) graph.\n" << UI::RESET;
                        manager.displayGraph();
                    } else if (preset == 4) {
                        manager.loadMultiCycleDeadlockPreset();
                        std::cout << UI::GREEN << "Loaded multi-cycle deadlock scenario.\n" << UI::RESET;
                        manager.displayGraph();
                    } else {
                        std::cout << UI::RED << "Invalid scenario choice.\n\n" << UI::RESET;
                    }
                    break;
                }

                case 2: {
                    int pid = 0;
                    int rid = 0;
                    if (!readInt("\nEnter Process ID (> 0): ", pid) ||
                        !readInt("Enter Resource ID (> 0): ", rid)) {
                        choice = 0;
                        break;
                    }

                    if (manager.addRequest(pid, rid)) {
                        std::cout << UI::GREEN << "Added request edge P" << pid
                                  << " -> R" << rid << ".\n\n" << UI::RESET;
                    } else {
                        std::cout << UI::RED
                                  << "Could not add request edge (IDs must be > 0, no duplicates, "
                                     "and process cannot request a resource it already holds).\n\n"
                                  << UI::RESET;
                    }
                    break;
                }

                case 3: {
                    int pid = 0;
                    int rid = 0;
                    if (!readInt("\nEnter Resource ID (> 0): ", rid) ||
                        !readInt("Enter Process ID (> 0): ", pid)) {
                        choice = 0;
                        break;
                    }

                    if (manager.addAllocation(pid, rid)) {
                        std::cout << UI::GREEN << "Added allocation edge R" << rid
                                  << " -> P" << pid << ".\n\n" << UI::RESET;
                    } else {
                        std::cout << UI::RED
                                  << "Could not add allocation edge (IDs must be > 0 and resource "
                                     "cannot already be allocated to another process).\n\n"
                                  << UI::RESET;
                    }
                    break;
                }

                case 4:
                    manager.displayGraph();
                    break;

                case 5: {
                    const CycleResult result = manager.detectDeadlock();
                    manager.displayCycleResult(result);
                    break;
                }

                case 6: {
                    const CycleResult current = manager.detectDeadlock();
                    if (!current.hasDeadlock) {
                        std::cout << UI::GREEN << "\nNo deadlock exists. Recovery not needed.\n\n"
                                  << UI::RESET;
                        break;
                    }

                    manager.displayCycleResult(current);
                    const int suggestedPid = manager.findProcessInCycle(current);
                    int mode = 0;
                    std::cout << "1. Auto-select victim in cycle (P" << suggestedPid << ")\n"
                              << "2. Choose Process ID manually\n";
                    if (!readInt("Select mode (1-2): ", mode)) {
                        choice = 0;
                        break;
                    }

                    int victimPid = -1;
                    if (mode == 1) {
                        victimPid = suggestedPid;
                    } else if (mode == 2) {
                        if (!readInt("Enter Process ID to terminate: ", victimPid)) {
                            choice = 0;
                            break;
                        }
                    } else {
                        std::cout << UI::RED << "Invalid mode choice.\n\n" << UI::RESET;
                        break;
                    }

                    const RecoveryResult res = manager.recoverByTermination(victimPid);
                    if (!res.actionApplied) {
                        std::cout << UI::RED << res.message << "\n\n" << UI::RESET;
                    } else if (res.deadlockResolved) {
                        std::cout << UI::GREEN << UI::BOLD << "[RECOVERY SUCCESS] " << UI::RESET
                                  << UI::GREEN << res.message << "\n" << UI::RESET;
                        manager.displayGraph();
                    } else {
                        std::cout << UI::YELLOW << UI::BOLD << "[PARTIAL RECOVERY] " << UI::RESET
                                  << UI::YELLOW << res.message << "\n" << UI::RESET;
                        manager.displayGraph();
                    }
                    break;
                }

                case 7: {
                    const CycleResult current = manager.detectDeadlock();
                    if (!current.hasDeadlock) {
                        std::cout << UI::GREEN << "\nNo deadlock exists. Recovery not needed.\n\n"
                                  << UI::RESET;
                        break;
                    }

                    manager.displayCycleResult(current);
                    const int suggestedRid = manager.findResourceInCycle(current);
                    int mode = 0;
                    std::cout << "1. Auto-select resource in cycle (R" << suggestedRid << ")\n"
                              << "2. Choose Resource ID manually\n";
                    if (!readInt("Select mode (1-2): ", mode)) {
                        choice = 0;
                        break;
                    }

                    int victimRid = -1;
                    if (mode == 1) {
                        victimRid = suggestedRid;
                    } else if (mode == 2) {
                        if (!readInt("Enter Resource ID to preempt: ", victimRid)) {
                            choice = 0;
                            break;
                        }
                    } else {
                        std::cout << UI::RED << "Invalid mode choice.\n\n" << UI::RESET;
                        break;
                    }

                    const RecoveryResult res = manager.recoverByPreemption(victimRid);
                    if (!res.actionApplied) {
                        std::cout << UI::RED << res.message << "\n\n" << UI::RESET;
                    } else if (res.deadlockResolved) {
                        std::cout << UI::GREEN << UI::BOLD << "[RECOVERY SUCCESS] " << UI::RESET
                                  << UI::GREEN << res.message << "\n" << UI::RESET;
                        manager.displayGraph();
                    } else {
                        std::cout << UI::YELLOW << UI::BOLD << "[PARTIAL RECOVERY] " << UI::RESET
                                  << UI::YELLOW << res.message << "\n" << UI::RESET;
                        manager.displayGraph();
                    }
                    break;
                }

                case 8:
                    manager.clear();
                    std::cout << UI::GREEN << "RAG cleared.\n\n" << UI::RESET;
                    break;

                case 0:
                    std::cout << UI::GREEN << "Exiting Deadlock / RAG...\n\n" << UI::RESET;
                    break;

                default:
                    std::cout << UI::RED << "Invalid option. Enter 0-8.\n\n" << UI::RESET;
            }
        }
    }

} // namespace DeadlockCore
