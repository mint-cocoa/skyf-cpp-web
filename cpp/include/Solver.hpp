#pragma once

#include "PatternCache.hpp"
#include "Puzzle.hpp"

#include <string>
#include <vector>

namespace sky {

class Solver {
public:
    explicit Solver(Puzzle &puzzle) : puzzle_(puzzle) {}
    bool solve();

private:
    struct Position {
        int row = -1;
        int col = -1;
    };

    Puzzle &puzzle_;
    int backtrackDepth_ = 0;  // 백트래킹 깊이 추적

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

    bool backtrack();
    void findMRVCell(Position &pos) const;
    int rowScore(int row) const;
    int colScore(int col) const;

    bool validateSolution() const;
    bool checkClue(int index, int dir) const;
    int visibleLine(const std::vector<int> &line) const;
};

} // namespace sky
