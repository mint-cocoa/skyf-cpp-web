#pragma once

#include "PatternCache.hpp"
#include "Puzzle.hpp"

#include <string>
#include <vector>

namespace sky {

enum class LogLevel {
    NONE = 0,      // No logging
    ERROR = 1,     // Only errors and conflicts
    WARNING = 2,   // Errors + warnings
    INFO = 3,      // Errors + warnings + major steps (SET, BACKTRACK)
    DEBUG = 4,     // All information including deductions
    VERBOSE = 5    // Everything including domain changes
};

class Solver {
public:
    explicit Solver(Puzzle &puzzle) : puzzle_(puzzle) {}
    bool solve();
    
    void setLogLevel(LogLevel level) { logLevel_ = level; }
    LogLevel getLogLevel() const { return logLevel_; }
    
    void setVisualMode(bool enabled) { visualMode_ = enabled; }
    bool getVisualMode() const { return visualMode_; }
    
    void setAnimationDelay(int milliseconds) { animationDelayMs_ = milliseconds; }
    int getAnimationDelay() const { return animationDelayMs_; }

private:
    struct Position {
        int row = -1;
        int col = -1;
    };

    Puzzle &puzzle_;
    int backtrackDepth_ = 0;  // 백트래킹 깊이 추적
    LogLevel logLevel_ = LogLevel::INFO;  // Default log level
    bool visualMode_ = false;  // Visual board update mode
    int animationDelayMs_ = 100;  // Delay between updates in milliseconds

    bool initialPropagate();

    bool assignWithReason(int row, int col, int value, const std::string &reason);
    bool setValue(int row, int col, int value);
    bool removeFromDomain(int row, int col, int value);
    bool checkDomainAndPropagate(int row, int col);
    bool propagateLine(int index, bool isRow);
    bool pruneDirection(int index, bool isRow, int clue, bool fromFront);
    bool applyEdgePatterns(int index, bool isRow, int left, int right);
    bool applyPatternCache(int index, bool isRow);
    void extractLine(int index, bool isRow, std::vector<Cell> &line) const;
    void getClues(int index, bool isRow, int &front, int &back) const;
    bool checkVisibility(const std::vector<Cell> &line, int clue, bool forward) const;
    void countForward(const std::vector<Cell> &line, int &visible, int &unassigned) const;
    void countBackward(const std::vector<Cell> &line, int &visible, int &unassigned) const;
    bool propagateRow(int row, int skipCol, int value);
    bool propagateCol(int col, int skipRow, int value);
    void logBoard(const std::string &tag) const;
    void showVisualBoard(const std::string &action, int row, int col, int value) const;
    void clearScreen() const;
    
    // Logging helpers
    void log(LogLevel level, const std::string &message) const;
    template<typename... Args>
    void logf(LogLevel level, const char* format, Args... args) const;

    bool backtrack();
    void findMRVCell(Position &pos) const;
    int rowScore(int row) const;
    int colScore(int col) const;

    bool validateSolution() const;
    bool checkClue(int index, int dir) const;
    int visibleLine(const std::vector<int> &line) const;
};

} // namespace sky
