#pragma once

#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#endif

namespace UI {

    // Core ANSI color constants (backward-compatible)
    const std::string RESET   = "\033[0m";
    const std::string BOLD    = "\033[1m";
    const std::string CYAN    = "\033[36m";
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string YELLOW  = "\033[33m";

    // Extended ANSI palette
    const std::string MAGENTA = "\033[35m";
    const std::string WHITE   = "\033[97m";
    const std::string DIM     = "\033[2m";
    const std::string GOLD    = "\033[38;2;255;215;80m";
    const std::string BG_DARK = "\033[40m";

    inline void sleepMs(int ms) {
        if (ms > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
    }

    inline void clearScreen() {
        std::cout << "\033[2J\033[H" << std::flush;
    }

    inline void initTerminal() {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE && hOut != nullptr) {
            DWORD mode = 0;
            if (GetConsoleMode(hOut, &mode)) {
                SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            }
        }
#endif
        clearScreen();
    }

    inline void typePrint(const std::string& text, int delayMs = 12) {
        for (const char ch : text) {
            std::cout << ch << std::flush;
            sleepMs(delayMs);
        }
    }

    inline void printBootBanner() {
        std::cout << CYAN << BOLD
                  << "==============================================\n"
                  << "   VISION.exe // SYSTEM RECOVERY TERMINAL     \n"
                  << "==============================================\n"
                  << RESET;
    }

    inline void printModuleHeader(const std::string& title, const std::string& alert) {
        std::cout << "\n" << YELLOW << BOLD << ">>> " << title << RESET << "\n";
        std::cout << RED << "[ALERT] " << alert << RESET << "\n\n";
    }

    inline void drawIntegrityBar(int percent) {
        const int clamped = std::clamp(percent, 0, 100);
        constexpr int totalBlocks = 16;
        const int filled = (clamped * totalBlocks) / 100;
        const int empty = totalBlocks - filled;

        std::string barColor = RED;
        if (clamped >= 100) {
            barColor = GREEN;
        } else if (clamped >= 50) {
            barColor = YELLOW;
        }

        std::cout << WHITE << BOLD << "SYSTEM INTEGRITY: " << RESET
                  << barColor << BOLD << "[";
        for (int i = 0; i < filled; ++i) {
            std::cout << "█";
        }
        std::cout << DIM;
        for (int i = 0; i < empty; ++i) {
            std::cout << "░";
        }
        std::cout << RESET << barColor << BOLD << "] " << clamped << "%" << RESET << "\n";
    }

    inline void drawVisionCore(int integrity) {
        if (integrity >= 100) {
            std::cout << CYAN << BOLD
                      << "         . ░▒▓▒░ .         " << GREEN << "  [CORE: STABILIZED]\n" << CYAN
                      << "       ░▒  ▄███▄  ▒░       " << RESET << DIM << "  Neural Matrix : SYNCED\n" << CYAN << BOLD
                      << "      ▒░ ▄██" << GOLD << "███" << CYAN << "██▄ ░▒      " << GREEN << "  Kernel Pulse  : OPTIMAL\n" << CYAN
                      << "       ░▒  ▀███▀  ▒░       " << RESET << DIM << "  Threat Level  : 0.00%\n" << CYAN << BOLD
                      << "         ' ░▒▓▒░ '         " << RESET << "\n";
        } else {
            const std::string glitch = (integrity >= 50) ? YELLOW : MAGENTA;
            std::cout << RED << BOLD
                      << "         . ░▒▓▒░ .         " << RED << "  [CORE: FRACTURED]\n"
                      << "       ░▒  ▄█" << glitch << "▓" << RED << "█▄  ▒░       " << RESET << DIM << "  Kernel Signal : UNSTABLE\n" << RED << BOLD
                      << "      ▒░ ▄█" << glitch << "░█▓█░" << RED << "█▄ ░▒      " << YELLOW << "  Recovery Mode : ACTIVE\n" << RED << BOLD
                      << "       ░▒  ▀█" << glitch << "▓" << RED << "█▀  ▒░       " << RESET << DIM << "  Integrity     : " << integrity << "%\n" << RED << BOLD
                      << "         ' ░▒▓▒░ '         " << RESET << "\n";
        }
    }

    inline std::string edithPixelColor(char c) {
        switch (c) {
            case 'D': return "\033[48;2;15;15;75m  \033[0m";    // Dark navy outline
            case 'P': return "\033[48;2;215;75;130m  \033[0m";  // Pink hair
            case 'C': return "\033[48;2;80;240;240m  \033[0m";  // Cyan glasses / headband
            case 'W': return "\033[48;2;245;245;245m  \033[0m"; // White face / hand
            case 'T': return "\033[48;2;45;165;195m  \033[0m";  // Teal jumpsuit
            default:  return "  ";                              // Transparent background
        }
    }

    inline void renderEdithFrame(const std::vector<std::string>& frame, const std::string& caption) {
        clearScreen();
        std::cout << CYAN << BOLD
                  << "  █ █ ███   ███   ▄█▄ █   █   " << GOLD << "███ ██▄ ███ ███ █ █\n" << CYAN
                  << "  █ █  █     █    █ █ ██ ██   " << GOLD << "█   █ █  █   █  █ █\n" << CYAN
                  << "  ███  █     █    ███ █ █ █   " << GOLD << "██  █ █  █   █  ███\n" << CYAN
                  << "  █ █  █     █    █ █ █   █   " << GOLD << "█   █ █  █   █  █ █\n" << CYAN
                  << "  █ █ ███   ███   █ █ █   █   " << GOLD << "███ ██▀ ███  █  █ █\n" << RESET
                  << DIM << "  [E.D.I.T.H. TACTICAL RECOVERY PROTOCOL ENGAGED]\n\n" << RESET;
        for (const auto& row : frame) {
            std::cout << "    ";
            for (const char px : row) {
                std::cout << edithPixelColor(px);
            }
            std::cout << "\n";
        }
        std::cout << "\n" << CYAN << BOLD << "    " << caption << RESET << "\n" << std::flush;
    }

    inline void playEdithWave() {
        const std::vector<std::string> frame1 = {
            "..DDD.........",
            ".DPPDDDDD.....",
            ".DPCDPPPPD....",
            "..DDPPPPPPD...",
            "..DPDDDDDDD...",
            "..DWDCCWDCCD..",
            "..DWDCCWDCCD..",
            "...DWWWWWWDD..",
            "...DDDDDDDD.DW",
            "..DTTDWTTD.DTD",
            ".DT.DTTTTDDTD.",
            ".DWD.DTTTTTD..",
            "..DD.DTTTTD...",
            ".....DTDDTD...",
            ".....DTDDTD...",
            "....DDD..DDD.."
        };

        const std::vector<std::string> frame2 = {
            "..DDD.........",
            ".DPPDDDDD.....",
            ".DPCDPPPPD....",
            "..DDPPPPPPD...",
            "..DPDDDDDDD...",
            "..DWDCCWDCCD..",
            "..DWDCCWDCCD..",
            "...DWWWWWWDDW.",
            "...DDDDDDDDTD.",
            "..DTTDWTTDTD..",
            ".DT.DTTTTDD...",
            ".DWD.DTTTTD...",
            "..DD.DTTTTD...",
            ".....DTDDTD...",
            ".....DTDDTD...",
            "....DDD..DDD.."
        };

        for (int i = 0; i < 6; ++i) {
            renderEdithFrame((i % 2 == 0) ? frame1 : frame2,
                             (i % 2 == 0) ? "*wave*  Hi! Ready to recover VISION.exe?"
                                          : " *wave* Hi! Ready to recover VISION.exe?");
            sleepMs(300);
        }
        sleepMs(500);
    }

    inline void playCrisisIntro() {
        initTerminal();

        std::cout << RED << BOLD
                  << "╔══════════════════════════════════════════════════════════════════╗\n"
                  << "║           CRITICAL SYSTEM FAILURE // CORE FRACTURED              ║\n"
                  << "╚══════════════════════════════════════════════════════════════════╝\n"
                  << RESET << "\n";
        drawVisionCore(0);
        std::cout << "\n";

        std::cout << CYAN << BOLD << "[J.A.R.V.I.S.] " << RESET << YELLOW;
        typePrint("Cognitive execution pipeline stalled. Process starvation detected.\n", 18);

        std::cout << MAGENTA << BOLD << "[F.R.I.D.A.Y.] " << RESET << YELLOW;
        typePrint("Synthezoid memory sectors fragmented. Contiguous allocation critical.\n", 18);

        std::cout << YELLOW << BOLD << "[Dum-E]       " << RESET << RED;
        typePrint("[WHIRRS IN PANIC] Circular resource hold trapped in logic matrix. Deadlock active!\n", 18);

        std::cout << GREEN << BOLD << "[U]           " << RESET << RED;
        typePrint("[FRANTIC SERVO BEEPS] Neural threads colliding! Race conditions corrupting registers!\n", 18);

        std::cout << RESET;
        sleepMs(1400);
        playEdithWave();
    }

    inline void drawBigVisionHologram() {
        const std::string deepBlue = "\033[38;2;30;144;255m";
        const std::string holoCyan = "\033[38;2;90;235;255m";
        const std::string coreGlow = "\033[38;2;220;250;255m";

        std::cout << deepBlue << BOLD
                  << "                     . · ░ ▒ ▓ █ ▓ ▒ ░ · .\n"
                  << "                 · ░ ▒ ▓ ╱ │ ╲ * ╱ │ ╲ ▓ ▒ ░ ·\n" << holoCyan
                  << "               ░ ▒ ▓ ╱   · ░ ▒ ▓ ▒ ░ ·   ╲ ▓ ▒ ░\n"
                  << "              ▒ ▓ ─ ·  ░ ▒ ▓ " << coreGlow << "█ ✦ █" << holoCyan << " ▓ ▒ ░  · ─ ▓ ▒\n"
                  << "             ▒ ▓ │  ░ ▒ ▓ " << coreGlow << "█ ✦ " << GOLD << "★" << coreGlow << " ✦ █" << holoCyan << " ▓ ▒ ░  │ ▓ ▒\n"
                  << "              ▒ ▓ ─ ·  ░ ▒ ▓ " << coreGlow << "█ ✦ █" << holoCyan << " ▓ ▒ ░  · ─ ▓ ▒\n"
                  << "               ░ ▒ ▓ ╲   · ░ ▒ ▓ ▒ ░ ·   ╱ ▓ ▒ ░\n" << deepBlue
                  << "                 · ░ ▒ ▓ ╲ │ ╱ * ╲ │ ╱ ▓ ▒ ░ ·\n"
                  << "                     ' · ░ ▒ ▓ █ ▓ ▒ ░ · '\n" << RESET;
    }

    inline void playVisionRestored() {
        for (int frame = 0; frame < 3; ++frame) {
            clearScreen();
            std::cout << CYAN << BOLD
                      << "╔══════════════════════════════════════════════════════════════════╗\n"
                      << "║       E.D.I.T.H. HANDOFF COMPLETE // VISION.exe ONLINE           ║\n"
                      << "╚══════════════════════════════════════════════════════════════════╝\n"
                      << RESET << "\n";
            drawBigVisionHologram();
            std::cout << "\n          ";
            drawIntegrityBar(100);
            std::cout << "\n";
            if (frame == 2) {
                std::cout << "          " << CYAN << BOLD << "[VISION.exe]: " << RESET << WHITE << BOLD;
                typePrint("\"Thank you, E.D.I.T.H. I am back online.\"\n" + RESET, 20);
            } else {
                std::cout << "          " << CYAN << ">>> Reconstructing Vision holographic matrix...\n" << RESET << std::flush;
            }
            sleepMs(450);
        }
        sleepMs(2000);
    }

} // namespace UI
