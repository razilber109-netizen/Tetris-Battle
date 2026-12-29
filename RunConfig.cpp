#include "RunConfig.h"

static bool isKnownFlag(const std::string& arg) {
    return arg == "-load" || arg == "-save" || arg == "-silent" || arg == "-path";
}

std::string RunConfig::buildFilePath(const std::string& filename) const {
    if (folderPath.empty() || folderPath == ".") {
        return filename;
    }

    char lastChar = folderPath.back();
    if (lastChar == '/' || lastChar == '\\') {
        return folderPath + filename;
    }

    return folderPath + '/' + filename;
}

bool parseCommandLineArgs(int argc, char* argv[], RunConfig& outConfig, std::string& outError) {
    outConfig = RunConfig();
    outError.clear();

    bool hasLoad = false;
    bool hasSave = false;
    bool hasPath = false;
    bool hasSilent = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-load") {
            if (hasLoad) {
                outError = "Duplicate flag: -load";
                return false;
            }
            if (hasSave) {
                outError = "Flags -load and -save are mutually exclusive.";
                return false;
            }
            hasLoad = true;
            outConfig.mode = RunMode::LOAD;
        }
        else if (arg == "-save") {
            if (hasSave) {
                outError = "Duplicate flag: -save";
                return false;
            }
            if (hasLoad) {
                outError = "Flags -load and -save are mutually exclusive.";
                return false;
            }
            hasSave = true;
            outConfig.mode = RunMode::SAVE;
        }
        else if (arg == "-silent") {
            if (hasSilent) {
                outError = "Duplicate flag: -silent";
                return false;
            }
            hasSilent = true;
            outConfig.silent = true;
        }
        else if (arg == "-path") {
            if (hasPath) {
                outError = "Duplicate flag: -path";
                return false;
            }
            if (i + 1 >= argc) {
                outError = "Missing folder path after -path.";
                return false;
            }

            std::string nextArg = argv[++i];
            if (nextArg.empty() || isKnownFlag(nextArg)) {
                outError = "Missing folder path after -path.";
                return false;
            }

            hasPath = true;
            outConfig.folderPath = nextArg;
        }
        else {
            outError = "Unknown argument: " + arg;
            return false;
        }
    }

    if (outConfig.silent && outConfig.mode != RunMode::LOAD) {
        outError = "Flag -silent can only be used with -load.";
        return false;
    }

    return true;
}
