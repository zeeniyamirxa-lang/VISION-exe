#include <iostream>
#include <limits>
#include <string>
#include "ui_theme.h"
#include "scheduling.h"
#include "memory.h"
#include "deadlock.h"
#include "sync.h"
#include "crisis_loader.h"

namespace {

    std::string getEdithStatusMessage(int integrity) {
        switch (integrity) {
            case 0:
                return "E.D.I.T.H.: \"All 4 subsystems are critical. Pick a module to begin recovery.\"";
            case 25:
                return "E.D.I.T.H.: \"First subsystem stabilized. Keep pushing, Operator.\"";
            case 50:
                return "E.D.I.T.H.: \"50% integrity restored. Core telemetry is stabilizing.\"";
            case 75:
                return "E.D.I.T.H.: \"One subsystem left. Clear it to bring VISION.exe back online.\"";
            default:
                return "E.D.I.T.H.: \"All subsystems stabilized. VISION.exe is fully operational.\"";
        }
    }

    void printMenuRow(int num,
                      const std::string& label,
                      const std::string& companion,
                      bool fixed,
                      const std::string& errorTag) {
        // Interior width between "║ " and " ║" is 68 chars:
        // "X. " (3) + label (38) + companion (14) + tag (13) = 68 chars.
        const std::string tag = fixed ? "[STABILIZED]" : errorTag;
        const std::string& tagColor = fixed ? UI::GREEN : UI::RED;

        std::string paddedLabel = label;
        if (paddedLabel.size() < 38) {
            paddedLabel.append(38 - paddedLabel.size(), ' ');
        }

        std::string paddedCompanion = companion;
        if (paddedCompanion.size() < 14) {
            paddedCompanion.append(14 - paddedCompanion.size(), ' ');
        }

        std::string paddedTag = tag;
        if (paddedTag.size() < 13) {
            paddedTag.append(13 - paddedTag.size(), ' ');
        }

        std::cout << UI::CYAN << "║ " << UI::WHITE << num << ". " << paddedLabel
                  << UI::GOLD << paddedCompanion
                  << tagColor << UI::BOLD << paddedTag << UI::RESET
                  << UI::CYAN << " ║\n" << UI::RESET;
    }

    void printDashboard(bool cpuFixed, bool memFixed, bool deadlockFixed, bool syncFixed, int integrity) {
        UI::clearScreen();

        std::cout << UI::CYAN << UI::BOLD
                  << "╔══════════════════════════════════════════════════════════════════════╗\n"
                  << "║           E.D.I.T.H. // TACTICAL RECOVERY HUD (VISION.exe)           ║\n"
                  << "╚══════════════════════════════════════════════════════════════════════╝\n"
                  << UI::RESET << "\n";

        UI::drawVisionCore(integrity);
        std::cout << "\n";
        UI::drawIntegrityBar(integrity);
        std::cout << "\n";

        const std::string& msgColor = (integrity == 100) ? UI::GREEN : (integrity >= 50 ? UI::YELLOW : UI::CYAN);
        std::cout << msgColor << UI::BOLD << getEdithStatusMessage(integrity) << UI::RESET << "\n\n";

        std::cout << UI::CYAN << UI::BOLD
                  << "╔══════════════════════════════════════════════════════════════════════╗\n"
                  << "║ SUBSYSTEM                                 AI UNIT      STATUS        ║\n"
                  << "╠══════════════════════════════════════════════════════════════════════╣\n"
                  << UI::RESET;

        printMenuRow(1, "Cognitive Core   (CPU Scheduling)", "[J.A.R.V.I.S.]", cpuFixed, "[CORRUPTED]");
        printMenuRow(2, "Memory Matrix    (Memory Allocation)", "[F.R.I.D.A.Y.]", memFixed, "[FRAGMENTED]");
        printMenuRow(3, "Logic Paradox    (Deadlock / RAG)", "[Dum-E]", deadlockFixed, "[DEADLOCKED]");
        printMenuRow(4, "Neural Sync      (Thread Sync)", "[U]", syncFixed, "[RACE ERROR]");

        std::cout << UI::CYAN
                  << "╠══════════════════════════════════════════════════════════════════════╣\n"
                  << "║ " << UI::YELLOW << "5. Replay Crisis Broadcast                                          " << UI::CYAN << " ║\n"
                  << "║ " << UI::GOLD   << "6. Load Pluggable Crisis File (.json)                               " << UI::CYAN << " ║\n"
                  << "║ " << UI::DIM    << "0. Exit Terminal                                                    " << UI::RESET << UI::CYAN << " ║\n"
                  << "╚══════════════════════════════════════════════════════════════════════╝\n"
                  << UI::RESET;
    }

    void printRecoveryConfirmation(const std::string& confirmation) {
        std::cout << "\n" << UI::GREEN << UI::BOLD << "[E.D.I.T.H.] " << confirmation << UI::RESET << "\n";
        UI::sleepMs(1400);
    }

} // namespace

int main(int argc, char* argv[]) {
    bool cpuFixed = false;
    bool memFixed = false;
    bool deadlockFixed = false;
    bool syncFixed = false;
    bool restoredShown = false;

    if (argc >= 3 && std::string(argv[1]) == "--crisis") {
        bool ok = CrisisLoader::runFile(argv[2], cpuFixed, memFixed, deadlockFixed, syncFixed);
        return ok ? 0 : 1;
    }

    UI::playCrisisIntro();

    int choice = -1;
    while (choice != 0) {
        const int integrity = (cpuFixed + memFixed + deadlockFixed + syncFixed) * 25;
        printDashboard(cpuFixed, memFixed, deadlockFixed, syncFixed, integrity);

        std::cout << "\n" << UI::WHITE << UI::BOLD << "Select subsystem (0-6): " << UI::RESET;

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                break;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << UI::RED << "Invalid input. Enter a number 0-6.\n" << UI::RESET;
            UI::sleepMs(550);
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                CpuCore::run();
                cpuFixed = true;
                printRecoveryConfirmation("Cognitive Core stabilized. J.A.R.V.I.S. reports pipeline nominal.");
                break;
            case 2:
                MemoryCore::run();
                memFixed = true;
                printRecoveryConfirmation("Memory Matrix defragmented. F.R.I.D.A.Y. confirms sectors aligned.");
                break;
            case 3:
                DeadlockCore::run();
                deadlockFixed = true;
                printRecoveryConfirmation("Logic Paradox resolved. Dum-E stops panicking and stands down.");
                break;
            case 4:
                SyncCore::run();
                syncFixed = true;
                printRecoveryConfirmation("Neural Sync locked in. U chirps a happy confirmation beep!");
                break;
            case 5:
                UI::playCrisisIntro();
                break;
            case 6:
                CrisisLoader::run(cpuFixed, memFixed, deadlockFixed, syncFixed);
                if (cpuFixed && memFixed && deadlockFixed && syncFixed) {
                    restoredShown = true;
                }
                break;
            case 0:
                std::cout << UI::GREEN << UI::BOLD << "Shutting down VISION.exe...\n" << UI::RESET;
                break;
            default:
                std::cout << UI::RED << "Invalid option. Enter a number 0-6.\n" << UI::RESET;
                UI::sleepMs(550);
                break;
        }

        const int newIntegrity = (cpuFixed + memFixed + deadlockFixed + syncFixed) * 25;
        if (newIntegrity == 100 && !restoredShown) {
            restoredShown = true;
            UI::playVisionRestored();
        }
    }

    return 0;
}
