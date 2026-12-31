#include "crisis_loader.h"
#include "deadlock.h"
#include "memory.h"
#include "scheduling.h"
#include "sync.h"
#include "ui_theme.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

    // Lightweight recursive-descent JSON value representation (zero external deps).
    struct JsonValue {
        enum class Type { Null, Bool, Number, String, Array, Object };

        Type type = Type::Null;
        bool boolVal = false;
        double numVal = 0.0;
        std::string strVal;
        std::vector<JsonValue> arrVal;
        std::map<std::string, JsonValue> objVal;

        bool isObject() const { return type == Type::Object; }
        bool isArray() const { return type == Type::Array; }
        bool isString() const { return type == Type::String; }
        bool isNumber() const { return type == Type::Number; }

        bool has(const std::string& key) const {
            return type == Type::Object && objVal.find(key) != objVal.end();
        }

        const JsonValue& get(const std::string& key) const {
            static const JsonValue empty;
            if (type != Type::Object) return empty;
            auto it = objVal.find(key);
            return (it != objVal.end()) ? it->second : empty;
        }

        std::string asString(const std::string& fallback = "") const {
            return (type == Type::String) ? strVal : fallback;
        }

        int asInt(int fallback = 0) const {
            return (type == Type::Number) ? static_cast<int>(numVal) : fallback;
        }

        double asDouble(double fallback = 0.0) const {
            return (type == Type::Number) ? numVal : fallback;
        }

        bool asBool(bool fallback = false) const {
            return (type == Type::Bool) ? boolVal : fallback;
        }
    };

    class JsonParser {
    private:
        const std::string& src;
        std::size_t pos = 0;

        void skipWs() {
            while (pos < src.size() && std::isspace(static_cast<unsigned char>(src[pos]))) {
                ++pos;
            }
        }

        char peek() {
            skipWs();
            return (pos < src.size()) ? src[pos] : '\0';
        }

        std::string parseString() {
            if (src[pos] != '"') throw std::runtime_error("Expected '\"'");
            ++pos;
            std::string out;
            while (pos < src.size()) {
                char c = src[pos++];
                if (c == '"') return out;
                if (c == '\\' && pos < src.size()) {
                    char esc = src[pos++];
                    switch (esc) {
                        case '"': out += '"'; break;
                        case '\\': out += '\\'; break;
                        case '/': out += '/'; break;
                        case 'n': out += '\n'; break;
                        case 'r': out += '\r'; break;
                        case 't': out += '\t'; break;
                        default: out += esc; break;
                    }
                } else {
                    out += c;
                }
            }
            throw std::runtime_error("Unterminated string");
        }

        JsonValue parseNumber() {
            std::size_t start = pos;
            if (src[pos] == '-') ++pos;
            while (pos < src.size() &&
                   (std::isdigit(static_cast<unsigned char>(src[pos])) ||
                    src[pos] == '.' || src[pos] == 'e' || src[pos] == 'E' ||
                    src[pos] == '+' || src[pos] == '-')) {
                if ((src[pos] == '+' || src[pos] == '-') && pos != start &&
                    src[pos - 1] != 'e' && src[pos - 1] != 'E') {
                    break;
                }
                ++pos;
            }
            JsonValue v;
            v.type = JsonValue::Type::Number;
            v.numVal = std::stod(src.substr(start, pos - start));
            return v;
        }

        JsonValue parseArray() {
            ++pos; // '['
            JsonValue v;
            v.type = JsonValue::Type::Array;
            if (peek() == ']') {
                ++pos;
                return v;
            }
            while (true) {
                v.arrVal.push_back(parseValue());
                char next = peek();
                if (next == ',') {
                    ++pos;
                } else if (next == ']') {
                    ++pos;
                    break;
                } else {
                    throw std::runtime_error("Expected ',' or ']' in array");
                }
            }
            return v;
        }

        JsonValue parseObject() {
            ++pos; // '{'
            JsonValue v;
            v.type = JsonValue::Type::Object;
            if (peek() == '}') {
                ++pos;
                return v;
            }
            while (true) {
                skipWs();
                std::string key = parseString();
                if (peek() != ':') throw std::runtime_error("Expected ':' after key");
                ++pos;
                v.objVal[key] = parseValue();
                char next = peek();
                if (next == ',') {
                    ++pos;
                } else if (next == '}') {
                    ++pos;
                    break;
                } else {
                    throw std::runtime_error("Expected ',' or '}' in object");
                }
            }
            return v;
        }

    public:
        explicit JsonParser(const std::string& s) : src(s) {}

        JsonValue parseValue() {
            char c = peek();
            if (c == '{') return parseObject();
            if (c == '[') return parseArray();
            if (c == '"') {
                JsonValue v;
                v.type = JsonValue::Type::String;
                v.strVal = parseString();
                return v;
            }
            if (c == 't' && src.compare(pos, 4, "true") == 0) {
                pos += 4;
                JsonValue v;
                v.type = JsonValue::Type::Bool;
                v.boolVal = true;
                return v;
            }
            if (c == 'f' && src.compare(pos, 5, "false") == 0) {
                pos += 5;
                JsonValue v;
                v.type = JsonValue::Type::Bool;
                v.boolVal = false;
                return v;
            }
            if (c == 'n' && src.compare(pos, 4, "null") == 0) {
                pos += 4;
                return JsonValue{};
            }
            if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
                return parseNumber();
            }
            throw std::runtime_error("Unexpected character in JSON");
        }
    };

    int parseEntityId(const std::string& label) {
        std::string digits;
        for (char c : label) {
            if (std::isdigit(static_cast<unsigned char>(c))) {
                digits += c;
            }
        }
        return digits.empty() ? -1 : std::stoi(digits);
    }

    int readIntPrompt(const std::string& prompt, int minVal, int maxVal) {
        int val = 0;
        while (true) {
            std::cout << UI::WHITE << UI::BOLD << prompt << UI::RESET;
            if (std::cin >> val && val >= minVal && val <= maxVal) {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return val;
            }
            if (std::cin.eof()) return minVal;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << UI::RED << "Enter a number between " << minVal << " and " << maxVal << ".\n" << UI::RESET;
        }
    }

    void pauseForUser() {
        std::cout << "\n" << UI::DIM << "Press Enter to continue..." << UI::RESET;
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    bool handleCpuCrisis(const JsonValue& root, bool& cpuFixed) {
        const JsonValue& broken = root.get("initial_broken_state");
        const JsonValue& recovery = root.get("expected_recovery");

        std::vector<Process> procs;
        for (const auto& item : broken.get("processes").arrVal) {
            Process p{};
            p.id = item.get("id").asInt();
            p.name = item.get("name").asString("P" + std::to_string(p.id));
            p.arrivalTime = item.get("arrivalTime").asInt();
            p.burstTime = item.get("burstTime").asInt();
            p.priority = item.get("priority").asInt(1);
            procs.push_back(p);
        }

        std::string faultyAlgo = broken.get("algorithm").asString("FCFS");
        double maxAvgWt = recovery.get("max_allowed_avg_waiting_time").asDouble(3.5);

        std::cout << UI::RED << UI::BOLD << "\n[CRISIS] Running broken CPU policy (" << faultyAlgo << ")...\n" << UI::RESET;
        CpuCore::ScheduleResult brokenRes =
            (faultyAlgo == "RoundRobin")
                ? CpuCore::runRoundRobin(procs, broken.get("time_quantum").asInt(2))
                : (faultyAlgo == "SJF"
                       ? CpuCore::runSJF(procs)
                       : (faultyAlgo == "Priority" ? CpuCore::runPriority(procs) : CpuCore::runFCFS(procs)));

        CpuCore::printGanttChart(brokenRes.timeline);
        CpuCore::printResultsTable(brokenRes);
        std::cout << UI::RED << "Avg Waiting Time = " << brokenRes.avgWaitingTime
                  << " (Threshold <= " << maxAvgWt << ") -> [FAIL]\n" << UI::RESET;

        std::cout << "\n" << UI::CYAN << "Choose recovery scheduling algorithm:\n" << UI::RESET
                  << "  1. SJF (Shortest Job First)\n"
                  << "  2. Priority Scheduling\n"
                  << "  3. Round Robin (Quantum = " << recovery.get("recommended_time_quantum").asInt(2) << ")\n";
        int pick = readIntPrompt("Select fix (1-3): ", 1, 3);

        CpuCore::ScheduleResult fixedRes =
            (pick == 1) ? CpuCore::runSJF(procs)
                        : (pick == 2 ? CpuCore::runPriority(procs)
                                     : CpuCore::runRoundRobin(procs, recovery.get("recommended_time_quantum").asInt(2)));

        CpuCore::printGanttChart(fixedRes.timeline);
        CpuCore::printResultsTable(fixedRes);

        if (fixedRes.avgWaitingTime <= maxAvgWt) {
            std::cout << UI::GREEN << UI::BOLD << "[RESOLVED] Avg Waiting Time = " << fixedRes.avgWaitingTime
                      << " <= " << maxAvgWt << " -> CpuCore [PASS]\n" << UI::RESET;
            cpuFixed = true;
            return true;
        }
        std::cout << UI::RED << "[STILL FAILING] Avg Waiting Time = " << fixedRes.avgWaitingTime
                  << " exceeds threshold " << maxAvgWt << ".\n" << UI::RESET;
        return false;
    }

    bool handleMemoryCrisis(const JsonValue& root, bool& memFixed) {
        const JsonValue& broken = root.get("initial_broken_state");
        const JsonValue& fault = root.get("fault_condition");
        const JsonValue& recovery = root.get("expected_recovery");

        std::vector<int> blockSizes;
        for (const auto& b : broken.get("free_blocks").arrVal) {
            blockSizes.push_back(b.isObject() ? b.get("size").asInt() : b.asInt());
        }

        const JsonValue& req = broken.has("incoming_request") ? broken.get("incoming_request") : broken.get("request");
        int pid1 = req.get("processId").asInt(1);
        int size1 = req.get("requestedSize").asInt(req.get("size").asInt(300));
        int maxWaste = recovery.get("max_allowed_block_waste").asInt(50);

        auto runStrategy = [&](const std::string& strategy, int& wasteOut, bool& subseqOk) {
            MemoryCore::MemoryManager mgr;
            mgr.initializeMemory(blockSizes);

            bool ok1 = false;
            if (strategy == "FirstFit") ok1 = mgr.allocateFirstFit(pid1, size1);
            else if (strategy == "BestFit") ok1 = mgr.allocateBestFit(pid1, size1);
            else ok1 = mgr.allocateWorstFit(pid1, size1);

            wasteOut = 0;
            for (std::size_t i = 0; i < mgr.getBlocks().size(); ++i) {
                const auto& blk = mgr.getBlocks()[i];
                if (blk.isAllocated && blk.processId == pid1) {
                    // Remaining split free block right after allocation
                    if (i + 1 < mgr.getBlocks().size() && !mgr.getBlocks()[i + 1].isAllocated) {
                        wasteOut = mgr.getBlocks()[i + 1].size;
                    }
                    break;
                }
            }

            subseqOk = ok1;
            if (ok1 && fault.has("subsequent_request")) {
                const auto& sreq = fault.get("subsequent_request");
                int pid2 = sreq.get("processId").asInt(2);
                int size2 = sreq.get("requestedSize").asInt(500);
                if (strategy == "FirstFit") subseqOk = mgr.allocateFirstFit(pid2, size2);
                else if (strategy == "BestFit") subseqOk = mgr.allocateBestFit(pid2, size2);
                else subseqOk = mgr.allocateWorstFit(pid2, size2);
            }

            mgr.displayMemoryMap();
            mgr.displayFragmentationStats();
            return ok1;
        };

        std::string faultyStrat = broken.get("allocation_strategy").asString(broken.get("faulty_strategy").asString("WorstFit"));
        std::cout << UI::RED << UI::BOLD << "\n[CRISIS] Running broken memory strategy (" << faultyStrat << ")...\n" << UI::RESET;
        int brokenWaste = 0;
        bool brokenSubseq = false;
        runStrategy(faultyStrat, brokenWaste, brokenSubseq);
        std::cout << UI::RED << "Leftover space in chosen block = " << brokenWaste
                  << " | Subsequent allocation: " << (brokenSubseq ? "OK" : "FAILED") << " -> [FAIL]\n" << UI::RESET;

        std::cout << "\n" << UI::CYAN << "Choose recovery allocation strategy:\n" << UI::RESET
                  << "  1. First Fit\n"
                  << "  2. Best Fit\n"
                  << "  3. Worst Fit\n";
        int pick = readIntPrompt("Select fix (1-3): ", 1, 3);
        std::string chosenStrat = (pick == 1) ? "FirstFit" : (pick == 2 ? "BestFit" : "WorstFit");

        int fixedWaste = 0;
        bool fixedSubseq = false;
        bool ok1 = runStrategy(chosenStrat, fixedWaste, fixedSubseq);

        if (ok1 && fixedWaste <= maxWaste && fixedSubseq) {
            std::cout << UI::GREEN << UI::BOLD << "[RESOLVED] Waste = " << fixedWaste
                      << " <= " << maxWaste << " -> MemoryCore [PASS]\n" << UI::RESET;
            memFixed = true;
            return true;
        }
        std::cout << UI::RED << "[STILL FAILING] Strategy " << chosenStrat
                  << " did not satisfy recovery criteria.\n" << UI::RESET;
        return false;
    }

    bool handleDeadlockCrisis(const JsonValue& root, bool& deadlockFixed) {
        const JsonValue& broken = root.get("initial_broken_state");
        DeadlockCore::DeadlockManager mgr;
        mgr.clear();

        for (const auto& edge : broken.get("allocations_R_to_P").arrVal) {
            int pid = parseEntityId(edge.get("process").asString());
            int rid = parseEntityId(edge.get("resource").asString());
            if (pid > 0 && rid > 0) mgr.addAllocation(pid, rid);
        }
        for (const auto& edge : broken.get("requests_P_to_R").arrVal) {
            int pid = parseEntityId(edge.get("process").asString());
            int rid = parseEntityId(edge.get("resource").asString());
            if (pid > 0 && rid > 0) mgr.addRequest(pid, rid);
        }

        std::cout << UI::RED << UI::BOLD << "\n[CRISIS] Inspecting Resource Allocation Graph...\n" << UI::RESET;
        mgr.displayGraph();
        auto res = mgr.detectDeadlock();
        mgr.displayCycleResult(res);

        while (res.hasDeadlock) {
            std::cout << "\n" << UI::CYAN << "Choose deadlock recovery action:\n" << UI::RESET
                      << "  1. Terminate a Process\n"
                      << "  2. Preempt a Resource\n"
                      << "  0. Abort\n";
            int pick = readIntPrompt("Select action (0-2): ", 0, 2);
            if (pick == 0) return false;

            if (pick == 1) {
                int pid = readIntPrompt("Enter Process ID to terminate (e.g. 1 for P1): ", 1, 99);
                auto rec = mgr.recoverByTermination(pid);
                std::cout << UI::YELLOW << rec.message << "\n" << UI::RESET;
            } else {
                int rid = readIntPrompt("Enter Resource ID to preempt (e.g. 1 for R1): ", 1, 99);
                auto rec = mgr.recoverByPreemption(rid);
                std::cout << UI::YELLOW << rec.message << "\n" << UI::RESET;
            }
            res = mgr.detectDeadlock();
            mgr.displayCycleResult(res);
        }

        std::cout << UI::GREEN << UI::BOLD << "[RESOLVED] No cycles remain -> DeadlockCore [PASS]\n" << UI::RESET;
        deadlockFixed = true;
        return true;
    }

    bool handleSyncCrisis(const JsonValue& root, bool& syncFixed) {
        const JsonValue& broken = root.get("initial_broken_state");
        int workers = broken.get("worker_count").asInt(4);
        int perWorker = broken.get("increments_per_worker").asInt(10000);
        int expected = workers * perWorker;

        std::cout << UI::RED << UI::BOLD << "\n[CRISIS] Running Unprotected Shared Counter ("
                  << workers << " threads x " << perWorker << ")...\n" << UI::RESET;
        int raceTotal = SyncCore::runSharedCounterRace(workers, perWorker);
        std::cout << UI::RED << "Expected: " << expected << " | Actual: " << raceTotal
                  << " | Lost Updates: " << (expected - raceTotal) << " -> [FAIL]\n" << UI::RESET;

        std::cout << "\n" << UI::CYAN << "Choose synchronization fix:\n" << UI::RESET
                  << "  1. Mutex Lock\n"
                  << "  2. Binary Semaphore\n";
        int pick = readIntPrompt("Select fix (1-2): ", 1, 2);

        int fixedTotal = (pick == 1) ? SyncCore::runMutexCounter(workers, perWorker)
                                     : SyncCore::runSemaphoreCounter(workers, perWorker);
        int lost = expected - fixedTotal;
        std::cout << "Expected: " << expected << " | Actual: " << fixedTotal << " | Lost Updates: " << lost << "\n";

        if (lost == 0) {
            std::cout << UI::GREEN << UI::BOLD << "[RESOLVED] Zero lost operations -> SyncCore [PASS]\n" << UI::RESET;
            syncFixed = true;
            return true;
        }
        return false;
    }

    void drawCrisisHud(const std::string& scenarioId,
                       const std::string& title,
                       const std::string& desc,
                       bool cpuFixed,
                       bool memFixed,
                       bool deadlockFixed,
                       bool syncFixed) {
        const int integrity = (cpuFixed + memFixed + deadlockFixed + syncFixed) * 25;
        UI::clearScreen();

        std::cout << UI::CYAN << UI::BOLD
                  << "╔══════════════════════════════════════════════════════════════════════╗\n"
                  << "║           E.D.I.T.H. // PLUGGABLE CRISIS DIAGNOSTIC HUD              ║\n"
                  << "╚══════════════════════════════════════════════════════════════════════╝\n"
                  << UI::RESET
                  << UI::GOLD << "Scenario: " << UI::WHITE << scenarioId << " — " << title << "\n"
                  << UI::DIM << desc << UI::RESET << "\n\n";

        UI::drawVisionCore(integrity);
        std::cout << "\n";
        UI::drawIntegrityBar(integrity);
        std::cout << "\n";

        auto printMod = [](const std::string& name, bool ok) {
            std::cout << "  " << (ok ? UI::GREEN : UI::RED) << UI::BOLD
                      << (ok ? "[STABILIZED]    " : "[FAULT DETECTED]")
                      << UI::RESET << " " << UI::WHITE << name << UI::RESET << "\n";
        };
        printMod("CpuCore      (CPU Scheduling)", cpuFixed);
        printMod("MemoryCore   (Memory Allocation)", memFixed);
        printMod("DeadlockCore (Deadlock / RAG)", deadlockFixed);
        printMod("SyncCore     (Thread Synchronization)", syncFixed);
        std::cout << "\n";
    }

    bool handleCombinedCrisis(const std::string& scenarioId,
                              const std::string& title,
                              const std::string& desc,
                              const JsonValue& root,
                              bool& cpuFixed,
                              bool& memFixed,
                              bool& deadlockFixed,
                              bool& syncFixed) {
        const JsonValue& mods = root.get("modules");

        cpuFixed = (mods.get("CpuCore").get("status").asString("PASS") == "PASS");
        memFixed = (mods.get("MemoryCore").get("status").asString("PASS") == "PASS");
        deadlockFixed = (mods.get("DeadlockCore").get("status").asString("PASS") == "PASS");
        syncFixed = (mods.get("SyncCore").get("status").asString("PASS") == "PASS");

        drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
        std::cout << UI::YELLOW << UI::BOLD
                  << "E.D.I.T.H.: \"Diagnostic complete. Resolving reported subsystem faults...\"\n"
                  << UI::RESET;
        UI::sleepMs(1100);

        if (!cpuFixed && mods.has("CpuCore")) {
            if (handleCpuCrisis(mods.get("CpuCore"), cpuFixed)) {
                drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
                UI::sleepMs(900);
            }
        }
        if (!memFixed && mods.has("MemoryCore")) {
            if (handleMemoryCrisis(mods.get("MemoryCore"), memFixed)) {
                drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
                UI::sleepMs(900);
            }
        }
        if (!deadlockFixed && mods.has("DeadlockCore")) {
            if (handleDeadlockCrisis(mods.get("DeadlockCore"), deadlockFixed)) {
                drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
                UI::sleepMs(900);
            }
        }
        if (!syncFixed && mods.has("SyncCore")) {
            if (handleSyncCrisis(mods.get("SyncCore"), syncFixed)) {
                drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
                UI::sleepMs(900);
            }
        }

        return cpuFixed && memFixed && deadlockFixed && syncFixed;
    }

} // namespace

namespace CrisisLoader {

    bool runFile(const std::string& filePath,
                 bool& cpuFixed,
                 bool& memFixed,
                 bool& deadlockFixed,
                 bool& syncFixed) {
        std::ifstream in(filePath);
        if (!in.is_open()) {
            std::cout << UI::RED << "Could not open crisis file: " << filePath << "\n" << UI::RESET;
            return false;
        }

        std::ostringstream ss;
        ss << in.rdbuf();
        std::string content = ss.str();

        JsonValue root;
        try {
            JsonParser parser(content);
            root = parser.parseValue();
        } catch (const std::exception& ex) {
            std::cout << UI::RED << "JSON parse error in " << filePath << ": " << ex.what() << "\n" << UI::RESET;
            return false;
        }

        std::string scenarioId = root.get("scenario_id").asString("UNKNOWN");
        std::string title = root.get("title").asString("Untitled Crisis");
        std::string target = root.get("target_module").asString();
        std::string desc = root.get("description").asString();

        bool resolved = false;
        if (target == "AllSubsystems") {
            resolved = handleCombinedCrisis(scenarioId, title, desc, root,
                                            cpuFixed, memFixed, deadlockFixed, syncFixed);
        } else {
            // Single-module crisis: the other 3 subsystems start stabilized (75% integrity)
            cpuFixed = (target != "CpuCore");
            memFixed = (target != "MemoryCore");
            deadlockFixed = (target != "DeadlockCore");
            syncFixed = (target != "SyncCore");

            drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
            std::cout << UI::YELLOW << UI::BOLD
                      << "E.D.I.T.H.: \"75% system integrity. Only " << target
                      << " is reporting a fault.\"\n" << UI::RESET;
            UI::sleepMs(1000);

            if (target == "CpuCore") resolved = handleCpuCrisis(root, cpuFixed);
            else if (target == "MemoryCore") resolved = handleMemoryCrisis(root, memFixed);
            else if (target == "DeadlockCore") resolved = handleDeadlockCrisis(root, deadlockFixed);
            else if (target == "SyncCore") resolved = handleSyncCrisis(root, syncFixed);
            else {
                std::cout << UI::RED << "Unknown target_module: " << target << "\n" << UI::RESET;
            }

            if (resolved) {
                drawCrisisHud(scenarioId, title, desc, cpuFixed, memFixed, deadlockFixed, syncFixed);
            }
        }

        if (resolved && cpuFixed && memFixed && deadlockFixed && syncFixed) {
            UI::playVisionRestored();
        } else {
            pauseForUser();
        }
        return resolved;
    }

    void run(bool& cpuFixed, bool& memFixed, bool& deadlockFixed, bool& syncFixed) {
        UI::clearScreen();
        std::cout << UI::CYAN << UI::BOLD
                  << "╔══════════════════════════════════════════════════════════════════════╗\n"
                  << "║                 PLUGGABLE CRISIS SCENARIOS (.json)                   ║\n"
                  << "╚══════════════════════════════════════════════════════════════════════╝\n"
                  << UI::RESET << "\n";

        std::vector<fs::path> files;
        const fs::path folder = "Pluggable_Crisis_Tests";
        if (fs::exists(folder) && fs::is_directory(folder)) {
            for (const auto& entry : fs::directory_iterator(folder)) {
                if (entry.is_regular_file() && entry.path().extension() == ".json") {
                    files.push_back(entry.path());
                }
            }
        }

        for (std::size_t i = 0; i < files.size(); ++i) {
            std::cout << UI::WHITE << "  " << (i + 1) << ". " << UI::CYAN << files[i].filename().string() << UI::RESET << "\n";
        }
        std::cout << UI::WHITE << "  " << (files.size() + 1) << ". " << UI::YELLOW << "Enter custom .json file path\n" << UI::RESET;
        std::cout << UI::DIM << "  0. Return to Dashboard\n\n" << UI::RESET;

        int choice = readIntPrompt("Select crisis file: ", 0, static_cast<int>(files.size() + 1));
        if (choice == 0) return;

        std::string selectedPath;
        if (choice <= static_cast<int>(files.size())) {
            selectedPath = files[static_cast<std::size_t>(choice - 1)].string();
        } else {
            std::cout << UI::WHITE << "Enter .json file path: " << UI::RESET;
            std::getline(std::cin, selectedPath);
        }

        if (!selectedPath.empty()) {
            runFile(selectedPath, cpuFixed, memFixed, deadlockFixed, syncFixed);
        }
    }

} // namespace CrisisLoader
