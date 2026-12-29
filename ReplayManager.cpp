#include "ReplayManager.h"
#include "GameConfig.h"
#include <fstream>
#include <sstream>

std::string pieceTypeToString(TetrominoType type) {
    switch (type) {
    case TetrominoType::I:     return "I";
    case TetrominoType::O:     return "O";
    case TetrominoType::T:     return "T";
    case TetrominoType::S:     return "S";
    case TetrominoType::Z:     return "Z";
    case TetrominoType::J:     return "J";
    case TetrominoType::L:     return "L";
    case TetrominoType::DRILL: return "DRILL";
    case TetrominoType::LASER: return "LASER";
    default:                   return "";
    }
}

bool stringToPieceType(const std::string& text, TetrominoType& outType) {
    if (text == "I")     { outType = TetrominoType::I;     return true; }
    if (text == "O")     { outType = TetrominoType::O;     return true; }
    if (text == "T")     { outType = TetrominoType::T;     return true; }
    if (text == "S")     { outType = TetrominoType::S;     return true; }
    if (text == "Z")     { outType = TetrominoType::Z;     return true; }
    if (text == "J")     { outType = TetrominoType::J;     return true; }
    if (text == "L")     { outType = TetrominoType::L;     return true; }
    if (text == "DRILL") { outType = TetrominoType::DRILL; return true; }
    if (text == "LASER") { outType = TetrominoType::LASER; return true; }
    return false;
}

std::string moveActionToString(MoveAction action) {
    switch (action) {
    case MoveAction::LEFT:       return "LEFT";
    case MoveAction::RIGHT:      return "RIGHT";
    case MoveAction::ROTATE_CW:  return "ROTATE_CW";
    case MoveAction::ROTATE_CCW: return "ROTATE_CCW";
    case MoveAction::SOFT_DROP:  return "SOFT_DROP";
    case MoveAction::HARD_DROP:  return "HARD_DROP";
    default:                     return "";
    }
}

bool stringToMoveAction(const std::string& text, MoveAction& outAction) {
    if (text == "LEFT")       { outAction = MoveAction::LEFT;       return true; }
    if (text == "RIGHT")      { outAction = MoveAction::RIGHT;      return true; }
    if (text == "ROTATE_CW")  { outAction = MoveAction::ROTATE_CW;  return true; }
    if (text == "ROTATE_CCW") { outAction = MoveAction::ROTATE_CCW; return true; }
    if (text == "SOFT_DROP")  { outAction = MoveAction::SOFT_DROP;  return true; }
    if (text == "HARD_DROP")  { outAction = MoveAction::HARD_DROP;  return true; }
    return false;
}

static bool hasExtraTokens(std::istringstream& iss) {
    std::string extra;
    return static_cast<bool>(iss >> extra);
}

static bool saveMovesFile(const std::string& filePath,
    const std::vector<MoveRecord>& moves,
    std::string& outError) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        outError = "Failed to open file for writing: " + filePath;
        return false;
    }

    for (const MoveRecord& rec : moves) {
        std::string actionText = moveActionToString(rec.action);
        if (actionText.empty()) {
            outError = "Invalid move action while writing: " + filePath;
            return false;
        }
        out << rec.cycle << ' ' << actionText << '\n';
    }

    if (!out.good()) {
        outError = "Error occurred while writing file: " + filePath;
        return false;
    }
    return true;
}

static bool loadMovesFile(const std::string& filePath,
    std::vector<MoveRecord>& outMoves,
    std::string& outError) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        outError = "Failed to open moves file: " + filePath;
        return false;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(in, line)) {
        ++lineNum;
        std::istringstream iss(line);
        std::string firstToken;
        if (!(iss >> firstToken)) {
            continue; // Ignore empty or whitespace-only lines.
        }

        // Parse cycle from firstToken and action from the second token.
        std::istringstream cycleStream(firstToken);
        int cycle = -1;
        char trailing = '\0';
        if (!(cycleStream >> cycle) || (cycleStream >> trailing) || cycle < 0) {
            outError = "Invalid cycle in " + filePath + " at line " + std::to_string(lineNum);
            return false;
        }

        std::string actionText;
        MoveAction action = MoveAction::LEFT;
        if (!(iss >> actionText) || !stringToMoveAction(actionText, action) || hasExtraTokens(iss)) {
            outError = "Invalid move record in " + filePath + " at line " + std::to_string(lineNum);
            return false;
        }

        outMoves.push_back({ cycle, action });
    }

    return true;
}

void ReplayManager::clear() {
    playerAMoves.clear();
    playerBMoves.clear();
    garbageGaps.clear();
    garbageReadIndex = 0;
    expectedResult = MatchResult();
}

void ReplayManager::recordMove(bool isPlayerA, int cycle, MoveAction action) {
    if (isPlayerA) {
        playerAMoves.push_back({ cycle, action });
    }
    else {
        playerBMoves.push_back({ cycle, action });
    }
}

void ReplayManager::recordGarbageGaps(int hole1, int hole2) {
    garbageGaps.push_back({ hole1, hole2 });
}

bool ReplayManager::getNextGarbageGaps(int& outHole1, int& outHole2) {
    if (garbageReadIndex >= garbageGaps.size()) {
        return false;
    }

    outHole1 = garbageGaps[garbageReadIndex].hole1;
    outHole2 = garbageGaps[garbageReadIndex].hole2;
    ++garbageReadIndex;
    return true;
}

bool ReplayManager::saveAll(const RunConfig& config,
    const std::vector<SpawnedPiece>& pieces,
    const MatchResult& result,
    std::string& outError) const {
    outError.clear();

    // 1. Write pieces.seq (PIECE records followed by GARBAGE records).
    const std::string piecesPath = config.buildFilePath("pieces.seq");
    {
        std::ofstream out(piecesPath);
        if (!out.is_open()) {
            outError = "Failed to open file for writing: " + piecesPath;
            return false;
        }

        for (const SpawnedPiece& entry : pieces) {
            std::string typeText = pieceTypeToString(entry.type);
            if (typeText.empty()) {
                outError = "Invalid piece type while writing: " + piecesPath;
                return false;
            }
            out << "PIECE " << typeText << ' ' << entry.spawnX << '\n';
        }

        for (const GarbageGaps& gaps : garbageGaps) {
            out << "GARBAGE " << gaps.hole1 << ' ' << gaps.hole2 << '\n';
        }

        if (!out.good()) {
            outError = "Error occurred while writing file: " + piecesPath;
            return false;
        }
    }

    // 2. Write a.moves and b.moves.
    if (!saveMovesFile(config.buildFilePath("a.moves"), playerAMoves, outError)) {
        return false;
    }
    if (!saveMovesFile(config.buildFilePath("b.moves"), playerBMoves, outError)) {
        return false;
    }

    // 3. Write expected.result.
    const std::string resultPath = config.buildFilePath("expected.result");
    {
        std::ofstream out(resultPath);
        if (!out.is_open()) {
            outError = "Failed to open file for writing: " + resultPath;
            return false;
        }

        out << "WINNER " << result.winner << '\n'
            << "END_CYCLE " << result.endCycle << '\n'
            << "P1_HEIGHT " << result.p1Height << '\n'
            << "P1_SCORE " << result.p1Score << '\n'
            << "P2_HEIGHT " << result.p2Height << '\n'
            << "P2_SCORE " << result.p2Score << '\n';

        if (!out.good()) {
            outError = "Error occurred while writing file: " + resultPath;
            return false;
        }
    }

    return true;
}

bool ReplayManager::loadAll(const RunConfig& config,
    std::vector<SpawnedPiece>& outPieces,
    std::string& outError) {
    clear();
    outPieces.clear();
    outError.clear();

    // 1. Load pieces.seq.
    const std::string piecesPath = config.buildFilePath("pieces.seq");
    {
        std::ifstream in(piecesPath);
        if (!in.is_open()) {
            outError = "Failed to open sequence file: " + piecesPath;
            return false;
        }

        std::string line;
        int lineNum = 0;
        while (std::getline(in, line)) {
            ++lineNum;
            std::istringstream iss(line);
            std::string tag;
            if (!(iss >> tag)) {
                continue; // Ignore empty or whitespace-only lines.
            }

            if (tag == "PIECE") {
                std::string typeText;
                int spawnX = -1;
                TetrominoType type = TetrominoType::NONE;
                if (!(iss >> typeText >> spawnX) || hasExtraTokens(iss)
                    || !stringToPieceType(typeText, type)
                    || spawnX < 0 || spawnX >= BOARD_WIDTH) {
                    outError = "Invalid PIECE record in " + piecesPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                outPieces.push_back({ type, spawnX });
            }
            else if (tag == "GARBAGE") {
                int hole1 = -1;
                int hole2 = -1;
                if (!(iss >> hole1 >> hole2) || hasExtraTokens(iss)
                    || hole1 < 0 || hole1 >= BOARD_WIDTH
                    || hole2 < 0 || hole2 >= BOARD_WIDTH
                    || hole1 == hole2) {
                    outError = "Invalid GARBAGE record in " + piecesPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                garbageGaps.push_back({ hole1, hole2 });
            }
            else {
                outError = "Unknown record '" + tag + "' in " + piecesPath + " at line " + std::to_string(lineNum);
                return false;
            }
        }
    }

    // 2. Load a.moves and b.moves.
    if (!loadMovesFile(config.buildFilePath("a.moves"), playerAMoves, outError)) {
        return false;
    }
    if (!loadMovesFile(config.buildFilePath("b.moves"), playerBMoves, outError)) {
        return false;
    }

    // 3. Load expected.result.
    const std::string resultPath = config.buildFilePath("expected.result");
    {
        std::ifstream in(resultPath);
        if (!in.is_open()) {
            outError = "Failed to open expected result file: " + resultPath;
            return false;
        }

        bool hasWinner = false;
        bool hasEndCycle = false;
        bool hasP1Height = false;
        bool hasP1Score = false;
        bool hasP2Height = false;
        bool hasP2Score = false;

        std::string line;
        int lineNum = 0;
        while (std::getline(in, line)) {
            ++lineNum;
            std::istringstream iss(line);
            std::string key;
            if (!(iss >> key)) {
                continue; // Ignore empty or whitespace-only lines.
            }

            if (key == "WINNER") {
                std::string value;
                if (hasWinner || !(iss >> value) || hasExtraTokens(iss)
                    || (value != "A" && value != "B" && value != "TIE")) {
                    outError = "Invalid WINNER line in " + resultPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                expectedResult.winner = value;
                hasWinner = true;
            }
            else if (key == "END_CYCLE") {
                int value = -1;
                if (hasEndCycle || !(iss >> value) || hasExtraTokens(iss) || value < 0) {
                    outError = "Invalid END_CYCLE line in " + resultPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                expectedResult.endCycle = value;
                hasEndCycle = true;
            }
            else if (key == "P1_HEIGHT") {
                int value = -1;
                if (hasP1Height || !(iss >> value) || hasExtraTokens(iss) || value < 0 || value > BOARD_HEIGHT) {
                    outError = "Invalid P1_HEIGHT line in " + resultPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                expectedResult.p1Height = value;
                hasP1Height = true;
            }
            else if (key == "P1_SCORE") {
                int value = -1;
                if (hasP1Score || !(iss >> value) || hasExtraTokens(iss) || value < 0) {
                    outError = "Invalid P1_SCORE line in " + resultPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                expectedResult.p1Score = value;
                hasP1Score = true;
            }
            else if (key == "P2_HEIGHT") {
                int value = -1;
                if (hasP2Height || !(iss >> value) || hasExtraTokens(iss) || value < 0 || value > BOARD_HEIGHT) {
                    outError = "Invalid P2_HEIGHT line in " + resultPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                expectedResult.p2Height = value;
                hasP2Height = true;
            }
            else if (key == "P2_SCORE") {
                int value = -1;
                if (hasP2Score || !(iss >> value) || hasExtraTokens(iss) || value < 0) {
                    outError = "Invalid P2_SCORE line in " + resultPath + " at line " + std::to_string(lineNum);
                    return false;
                }
                expectedResult.p2Score = value;
                hasP2Score = true;
            }
            else {
                outError = "Unknown key '" + key + "' in " + resultPath + " at line " + std::to_string(lineNum);
                return false;
            }
        }

        if (!hasWinner || !hasEndCycle || !hasP1Height || !hasP1Score || !hasP2Height || !hasP2Score) {
            outError = "Incomplete expected.result file (missing one or more required keys): " + resultPath;
            return false;
        }
    }

    return true;
}

bool ReplayManager::compareResults(const MatchResult& expected,
    const MatchResult& actual,
    std::string& outDiff) {
    outDiff.clear();
    std::ostringstream oss;

    if (expected.winner != actual.winner) {
        oss << "WINNER: expected " << expected.winner << ", actual " << actual.winner << '\n';
    }
    if (expected.endCycle != actual.endCycle) {
        oss << "END_CYCLE: expected " << expected.endCycle << ", actual " << actual.endCycle << '\n';
    }
    if (expected.p1Height != actual.p1Height) {
        oss << "P1_HEIGHT: expected " << expected.p1Height << ", actual " << actual.p1Height << '\n';
    }
    if (expected.p1Score != actual.p1Score) {
        oss << "P1_SCORE: expected " << expected.p1Score << ", actual " << actual.p1Score << '\n';
    }
    if (expected.p2Height != actual.p2Height) {
        oss << "P2_HEIGHT: expected " << expected.p2Height << ", actual " << actual.p2Height << '\n';
    }
    if (expected.p2Score != actual.p2Score) {
        oss << "P2_SCORE: expected " << expected.p2Score << ", actual " << actual.p2Score << '\n';
    }

    outDiff = oss.str();
    return outDiff.empty();
}
