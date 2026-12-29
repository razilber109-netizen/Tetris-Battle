#pragma once
#include <string>

// Selects whether the game runs interactively, records a replay, or replays from files.
enum class RunMode {
    NORMAL,
    SAVE,
    LOAD
};

// Holds parsed command-line options controlling replay mode, folder path, and silent execution.
struct RunConfig {
    RunMode mode = RunMode::NORMAL;
    std::string folderPath = ".";
    bool silent = false;

    // Joins folderPath and filename with '/' while handling ".", empty paths, and trailing slashes.
    std::string buildFilePath(const std::string& filename) const;
};

// Parses command-line arguments: [-path <folder>] -load|-save [-silent] in any order.
// Returns true on success; on failure, writes a descriptive message to outError and returns false.
bool parseCommandLineArgs(int argc, char* argv[], RunConfig& outConfig, std::string& outError);
