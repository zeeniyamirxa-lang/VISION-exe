#pragma once

#include <string>

namespace CrisisLoader {

    // Interactive menu to browse and execute pluggable .json crisis files.
    void run(bool& cpuFixed, bool& memFixed, bool& deadlockFixed, bool& syncFixed);

    // Executes a specific .json crisis file path (returns true if resolved).
    bool runFile(const std::string& filePath,
                 bool& cpuFixed,
                 bool& memFixed,
                 bool& deadlockFixed,
                 bool& syncFixed);

} // namespace CrisisLoader
