#include "Solver.hpp"

#include <array>
#include <climits>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>

namespace sky {

// Logging helper implementations
void Solver::log(LogLevel level, const std::string &message) const {
    if (logLevel_ >= level) {
        std::cout << message;
    }
}

void Solver::clearScreen() const {
    // ANSI escape code to clear screen and move cursor to top
    std::cout << "\033[2J\033[H" << std::flush;
}

void Solver::showVisualBoard(const std::string &action, int row, int col, int value) const {
    if (!visualMode_) return;
    
    clearScreen();
    
    const int CONTENT_WIDTH = 38;  // Width inside the box (excluding "║ " and " ║")
    
    // Show action header
    std::cout << "╔════════════════════════════════════════╗\n";
    std::cout << "║  Skyscraper Solver - Visual Mode       ║\n";
    std::cout << "╠════════════════════════════════════════╣\n";
    
    // Action line
    std::string actionLine = "Action: " + action;
    if (actionLine.length() > CONTENT_WIDTH) {
        actionLine = actionLine.substr(0, CONTENT_WIDTH - 3) + "...";
    }
    std::cout << "║ " << actionLine;
    for (size_t i = actionLine.length(); i < CONTENT_WIDTH; ++i) {
        std::cout << " ";
    }
    std::cout << " ║\n";
    
    // Cell line
    if (row >= 0 && col >= 0) {
        std::ostringstream cellStream;
        cellStream << "Cell: (" << (row + 1) << ", " << (col + 1) << ")";
        if (value > 0) {
            cellStream << " = " << value;
        }
        std::string cellLine = cellStream.str();
        
        std::cout << "║ " << cellLine;
        for (size_t i = cellLine.length(); i < CONTENT_WIDTH; ++i) {
            std::cout << " ";
        }
        std::cout << " ║\n";
    }
    
    // Depth line
    std::string depthLine = "Depth: " + std::to_string(backtrackDepth_);
    std::cout << "║ " << depthLine;
    for (size_t i = depthLine.length(); i < CONTENT_WIDTH; ++i) {
        std::cout << " ";
    }
    std::cout << " ║\n";
    
    std::cout << "╚════════════════════════════════════════╝\n\n";
    
    // Show the puzzle board with highlighting
    puzzle_.printVisual(std::cout);
    
    // Add a small delay for animation effect
    if (animationDelayMs_ > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(animationDelayMs_));
    }
}

bool Solver::solve() {
    if (!initialPropagate()) {
        return false;
    }
    if (!backtrack()) {
        return false;
    }
    return validateSolution();
}

bool Solver::initialPropagate() {
    int n = puzzle_.size();
    for (int i = 0; i < n; ++i) {
        int top = puzzle_.clues()[i];
        int bottom = puzzle_.clues()[n + i];
        int left = puzzle_.clues()[2 * n + i];
        int right = puzzle_.clues()[3 * n + i];
        if (top == 1) {
            if (!assignWithReason(0, i, n, "top clue 1")) {
                return false;
            }
        }
        if (top == n) {
            for (int k = 0; k < n; ++k) {
                if (!assignWithReason(k, i, k + 1, "top clue N")) {
                    return false;
                }
            }
        }
        if (bottom == 1) {
            if (!assignWithReason(n - 1, i, n, "bottom clue 1")) {
                return false;
            }
        }
        if (bottom == n) {
            for (int k = 0; k < n; ++k) {
                if (!assignWithReason(n - 1 - k, i, k + 1, "bottom clue N")) {
                    return false;
                }
            }
        }
        if (left == 1) {
            if (!assignWithReason(i, 0, n, "left clue 1")) {
                return false;
            }
        }
        if (left == n) {
            for (int k = 0; k < n; ++k) {
                if (!assignWithReason(i, k, k + 1, "left clue N")) {
                    return false;
                }
            }
        }
        if (right == 1) {
            if (!assignWithReason(i, n - 1, n, "right clue 1")) {
                return false;
            }
        }
        if (right == n) {
            for (int k = 0; k < n; ++k) {
                if (!assignWithReason(i, n - 1 - k, k + 1, "right clue N")) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool Solver::assignWithReason(int row, int col, int value, const std::string &reason) {
    Cell &cell = puzzle_.grid()[row][col];
    bool wasEmpty = (cell.value == 0);
    if (!setValue(row, col, value)) {
        return false;
    }
    if (wasEmpty && cell.value == value && !cell.loggedValue) {
        if (logLevel_ >= LogLevel::DEBUG) {
            if (!reason.empty()) {
                std::cout << "[deduce] (" << row + 1 << "," << col + 1 << ") <- " << value << " (" << reason << ")\n";
            } else {
                std::cout << "[deduce] (" << row + 1 << "," << col + 1 << ") <- " << value << "\n";
            }
        }
        if (logLevel_ >= LogLevel::VERBOSE) {
            std::string label = "deduce (" + std::to_string(row + 1) + "," + std::to_string(col + 1) + ") = " + std::to_string(value);
            if (!reason.empty()) {
                label += " - " + reason;
            }
            logBoard(label);
        }
    }
    if (cell.value == value) {
        cell.loggedValue = true;
    }
    return true;
}

bool Solver::setValue(int row, int col, int value) {
    Cell &cell = puzzle_.grid()[row][col];
    if (cell.value != 0) {
        return cell.value == value;
    }
    if (!cell.domain[value]) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[REJECT] cell (" << row + 1 << ", " << col + 1 << ") value=" << value 
                      << " not_in_domain\n";
        }
        return false;
    }
    bool shouldLog = (cell.value == 0);
    
    // 도메인에서 다른 값들 제거 (로깅 추가)
    std::vector<int> removedValues;
    for (int v = 1; v <= puzzle_.size(); ++v) {
        if (v != value && cell.domain[v]) {
            removedValues.push_back(v);
            cell.domain[v] = false;
            --cell.domainSize;
        }
    }
    
    if (shouldLog && !removedValues.empty() && logLevel_ >= LogLevel::VERBOSE) {
        std::cout << "[DOMAIN_REDUCE] cell (" << row + 1 << ", " << col + 1 << ") removed=[";
        for (size_t i = 0; i < removedValues.size(); ++i) {
            if (i > 0) std::cout << ",";
            std::cout << removedValues[i];
        }
        std::cout << "] keeping=" << value << "\n";
    }
    
    cell.domain[value] = true;
    cell.domainSize = 1;
    cell.value = value;
    
    // Show visual update
    if (visualMode_) {
        std::string action = "SET cell (" + std::to_string(row + 1) + ", " + std::to_string(col + 1) + ") = " + std::to_string(value);
        showVisualBoard(action, row, col, value);
    }
    
    if (shouldLog && logLevel_ >= LogLevel::INFO) {
        std::cout << "[SET] cell (" << row + 1 << ", " << col + 1 << ") = " << value << "\n";
    }
    
    if (!propagateRow(row, col, value)) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[CONFLICT] Row propagation failed for (" << row + 1 << ", " << col + 1 << ")\n";
        }
        return false;
    }
    if (!propagateCol(col, row, value)) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[CONFLICT] Column propagation failed for (" << row + 1 << ", " << col + 1 << ")\n";
        }
        return false;
    }
    if (!propagateLine(row, true)) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[CONFLICT] Row constraint check failed for row " << row + 1 << "\n";
        }
        return false;
    }
    if (!propagateLine(col, false)) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[CONFLICT] Column constraint check failed for col " << col + 1 << "\n";
        }
        return false;
    }
    
    if (shouldLog && logLevel_ >= LogLevel::VERBOSE) {
        std::string label = "SET (" + std::to_string(row + 1) + "," + std::to_string(col + 1) + ")";
        logBoard(label);
    }
    return true;
}

bool Solver::propagateRow(int row, int skipCol, int value) {
    int n = puzzle_.size();
    for (int c = 0; c < n; ++c) {
        if (c == skipCol) {
            continue;
        }
        if (!removeFromDomain(row, c, value)) {
            return false;
        }
    }
    return true;
}

bool Solver::propagateCol(int col, int skipRow, int value) {
    int n = puzzle_.size();
    for (int r = 0; r < n; ++r) {
        if (r == skipRow) {
            continue;
        }
        if (!removeFromDomain(r, col, value)) {
            return false;
        }
    }
    return true;
}

bool Solver::removeFromDomain(int row, int col, int value) {
    Cell &cell = puzzle_.grid()[row][col];
    if (!cell.domain[value]) {
        return true;
    }
    cell.domain[value] = false;
    --cell.domainSize;
    if (logLevel_ >= LogLevel::VERBOSE) {
        std::cout << "[REMOVE] cell (" << row + 1 << ", " << col + 1 << ") removed value " << value 
                  << " (domain size: " << cell.domainSize << ")\n";
    }
    return checkDomainAndPropagate(row, col);
}

bool Solver::checkDomainAndPropagate(int row, int col) {
    Cell &cell = puzzle_.grid()[row][col];
    if (cell.domainSize < 0) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[ERROR] cell (" << row + 1 << ", " << col + 1 << ") negative domain size\n";
        }
        return false;
    }
    if (cell.domainSize == 0) {
        if (logLevel_ >= LogLevel::ERROR) {
            std::cout << "[EMPTY_DOMAIN] cell (" << row + 1 << ", " << col + 1 << ") has no valid values\n";
        }
        return false;
    }
    if (cell.domainSize == 1 && cell.value == 0) {
        int chosen = 0;
        for (int v = 1; v <= puzzle_.size(); ++v) {
            if (cell.domain[v]) {
                chosen = v;
                break;
            }
        }
        if (chosen == 0) {
            if (logLevel_ >= LogLevel::ERROR) {
                std::cout << "[ERROR] cell (" << row + 1 << ", " << col + 1 << ") domain size=1 but no value found\n";
            }
            return false;
        }
        if (logLevel_ >= LogLevel::DEBUG) {
            std::cout << "[FORCED] cell (" << row + 1 << ", " << col + 1 << ") must be " << chosen 
                      << " (only option)\n";
        }
        if (!assignWithReason(row, col, chosen, "domain collapse")) {
            return false;
        }
        return true;
    }
    if (!propagateLine(row, true)) {
        return false;
    }
    if (!propagateLine(col, false)) {
        return false;
    }
    return true;
}

bool Solver::propagateLine(int index, bool isRow) {
    int front;
    int back;
    getClues(index, isRow, front, back);
    if (!pruneDirection(index, isRow, front, true)) {
        return false;
    }
    if (!pruneDirection(index, isRow, back, false)) {
        return false;
    }
    if (!applyEdgePatterns(index, isRow, front, back)) {
        return false;
    }
    if (!applyPatternCache(index, isRow)) {
        return false;
    }
    std::vector<Cell> line;
    line.resize(static_cast<std::size_t>(puzzle_.size()));
    extractLine(index, isRow, line);
    if (!checkVisibility(line, front, true)) {
        return false;
    }
    if (!checkVisibility(line, back, false)) {
        return false;
    }
    return true;
}

bool Solver::pruneDirection(int index, bool isRow, int clue, bool fromFront) {
    if (clue <= 0) {
        return true;
    }
    int n = puzzle_.size();
    for (int offset = 0; offset < n; ++offset) {
        int diff = clue - 1 - offset;
        if (diff <= 0) {
            break;
        }
        int row = isRow ? index : (fromFront ? offset : (n - 1 - offset));
        int col = isRow ? (fromFront ? offset : (n - 1 - offset)) : index;
        Cell &cell = puzzle_.grid()[row][col];
        int maxAllowed = n - diff;
        if (cell.value != 0) {
            if (cell.value > maxAllowed) {
                return false;
            }
        } else {
            for (int val = maxAllowed + 1; val <= n; ++val) {
                if (!removeFromDomain(row, col, val)) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool Solver::applyEdgePatterns(int index, bool isRow, int frontClue, int backClue) {
    int n = puzzle_.size();
    if (n < 2) {
        return true;
    }
    int frontRow = isRow ? index : 0;
    int frontCol = isRow ? 0 : index;
    int backRow = isRow ? index : (n - 1);
    int backCol = isRow ? (n - 1) : index;
    Cell &front = puzzle_.grid()[frontRow][frontCol];
    Cell &back = puzzle_.grid()[backRow][backCol];
    if (backClue == 2 && front.value == n) {
        if (back.value != 0) {
            if (back.value != n - 1) {
                return false;
            }
        } else {
            if (!back.domain[n - 1]) {
                return false;
            }
            if (!setValue(backRow, backCol, n - 1)) {
                return false;
            }
        }
    }
    if (frontClue == 2 && back.value == n) {
        if (front.value != 0) {
            if (front.value != n - 1) {
                return false;
            }
        } else {
            if (!front.domain[n - 1]) {
                return false;
            }
            if (!setValue(frontRow, frontCol, n - 1)) {
                return false;
            }
        }
    }
    return true;
}

bool Solver::applyPatternCache(int index, bool isRow) {
    int n = puzzle_.size();
    int front;
    int back;
    getClues(index, isRow, front, back);
    if (front == 0 || back == 0) {
        return true;
    }
    const auto &perms = PatternCache::lookup(n, static_cast<uint8_t>(front), static_cast<uint8_t>(back));
    if (perms.empty()) {
        return false;
    }
    std::vector<uint16_t> allowed(static_cast<std::size_t>(n), 0);
    int validCount = 0;
    for (const auto &perm : perms) {
        bool compatible = true;
        for (int pos = 0; pos < n && compatible; ++pos) {
            const Cell &cell = isRow ? puzzle_.grid()[index][pos] : puzzle_.grid()[pos][index];
            uint8_t value = perm[static_cast<std::size_t>(pos)];
            if (value == 0) {
                continue;
            }
            if (cell.value != 0 && cell.value != value) {
                compatible = false;
            } else if (cell.value == 0 && !cell.domain[value]) {
                compatible = false;
            }
        }
        if (!compatible) {
            continue;
        }
        ++validCount;
        for (int pos = 0; pos < n; ++pos) {
            uint8_t value = perm[static_cast<std::size_t>(pos)];
            if (value != 0) {
                allowed[static_cast<std::size_t>(pos)] |= static_cast<uint16_t>(1U << value);
            }
        }
    }
    if (validCount == 0) {
        return false;
    }
    for (int pos = 0; pos < n; ++pos) {
        Cell &cell = isRow ? puzzle_.grid()[index][pos] : puzzle_.grid()[pos][index];
        uint16_t mask = allowed[static_cast<std::size_t>(pos)];
        if (mask == 0) {
            return false;
        }
        if (cell.value != 0) {
            if ((mask & static_cast<uint16_t>(1U << cell.value)) == 0) {
                return false;
            }
        } else {
            for (int val = 1; val <= n; ++val) {
                if (cell.domain[val] && (mask & static_cast<uint16_t>(1U << val)) == 0) {
                    int row = isRow ? index : pos;
                    int col = isRow ? pos : index;
                    if (!removeFromDomain(row, col, val)) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

void Solver::extractLine(int index, bool isRow, std::vector<Cell> &line) const {
    int n = puzzle_.size();
    for (int i = 0; i < n; ++i) {
        line[static_cast<std::size_t>(i)] = isRow ? puzzle_.grid()[index][i] : puzzle_.grid()[i][index];
    }
}

void Solver::getClues(int index, bool isRow, int &front, int &back) const {
    int n = puzzle_.size();
    if (isRow) {
        front = puzzle_.clues()[2 * n + index];
        back = puzzle_.clues()[3 * n + index];
    } else {
        front = puzzle_.clues()[index];
        back = puzzle_.clues()[n + index];
    }
}

void Solver::countForward(const std::vector<Cell> &line, int &visible, int &unassigned) const {
    visible = 0;
    unassigned = 0;
    int tallest = 0;
    for (const Cell &cell : line) {
        if (cell.value != 0) {
            if (cell.value > tallest) {
                ++visible;
                tallest = cell.value;
            }
        } else {
            ++unassigned;
        }
    }
}

void Solver::countBackward(const std::vector<Cell> &line, int &visible, int &unassigned) const {
    visible = 0;
    unassigned = 0;
    int tallest = 0;
    for (auto it = line.rbegin(); it != line.rend(); ++it) {
        if (it->value != 0) {
            if (it->value > tallest) {
                ++visible;
                tallest = it->value;
            }
        } else {
            ++unassigned;
        }
    }
}

bool Solver::checkVisibility(const std::vector<Cell> &line, int clue, bool forward) const {
    if (clue == 0) {
        return true;
    }
    int visible = 0;
    int unassigned = 0;
    if (forward) {
        countForward(line, visible, unassigned);
    } else {
        countBackward(line, visible, unassigned);
    }
    if (visible > clue) {
        return false;
    }
    if (visible + unassigned < clue) {
        return false;
    }
    return true;
}

void Solver::logBoard(const std::string &tag) const {
    if (logLevel_ >= LogLevel::VERBOSE) {
        std::cout << "[board] " << (tag.empty() ? "state" : tag) << "\n";
        puzzle_.printVisual(std::cout);
        std::cout << "\n";
    }
}

bool Solver::backtrack() {
    Position pos;
    findMRVCell(pos);
    if (pos.row == -1) {
        if (logLevel_ >= LogLevel::INFO) {
            std::cout << "[COMPLETE] All cells filled successfully!\n";
        }
        return true;
    }
    const Cell &cell = puzzle_.grid()[pos.row][pos.col];
    if (cell.domainSize == 0) {
        if (logLevel_ >= LogLevel::DEBUG) {
            std::cout << "[PRUNED] depth=" << backtrackDepth_ << " cell (" << pos.row + 1 << ", " << pos.col + 1 << ") domain empty\n";
        }
        return false;
    }
    
    // 도메인의 값들을 리스트로 출력
    std::vector<int> availableValues;
    for (int v = 1; v <= puzzle_.size(); ++v) {
        if (cell.domain[v]) {
            availableValues.push_back(v);
        }
    }
    
    if (logLevel_ >= LogLevel::DEBUG) {
        std::cout << "[DEPTH] level=" << backtrackDepth_ << " cell=(" << pos.row + 1 << ", " << pos.col + 1 
                  << ") domain_size=" << cell.domainSize << " options=[";
        for (size_t i = 0; i < availableValues.size(); ++i) {
            if (i > 0) std::cout << ",";
            std::cout << availableValues[i];
        }
        std::cout << "]\n";
    }
    
    backtrackDepth_++;
    
    std::array<bool, kMaxN + 1> domainCopy = cell.domain;
    int tryCount = 0;
    for (int val = 1; val <= puzzle_.size(); ++val) {
        if (!domainCopy[static_cast<std::size_t>(val)]) {
            continue;
        }
        tryCount++;
        if (logLevel_ >= LogLevel::DEBUG) {
            std::cout << "[TRY] depth=" << backtrackDepth_ - 1 << " cell=(" << pos.row + 1 << ", " << pos.col + 1 
                      << ") value=" << val << " attempt=" << tryCount << "/" << cell.domainSize << "\n";
        }
        
        Puzzle snapshot = puzzle_;
        Solver branch(snapshot);
        branch.backtrackDepth_ = backtrackDepth_;
        branch.logLevel_ = logLevel_;  // Propagate log level to branch
        branch.visualMode_ = visualMode_;  // Propagate visual mode to branch
        branch.animationDelayMs_ = animationDelayMs_;  // Propagate animation delay
        
        // Show visual update for trying value
        if (visualMode_) {
            std::string action = "TRY [" + std::to_string(tryCount) + "/" + std::to_string(cell.domainSize) + 
                               "] depth=" + std::to_string(backtrackDepth_ - 1);
            showVisualBoard(action, pos.row, pos.col, val);
        }
        
        if (branch.setValue(pos.row, pos.col, val) && branch.backtrack()) {
            puzzle_ = std::move(snapshot);
            backtrackDepth_--;
            
            // Show visual update for success
            if (visualMode_) {
                std::string action = "SUCCESS depth=" + std::to_string(backtrackDepth_);
                showVisualBoard(action, pos.row, pos.col, val);
            }
            
            if (logLevel_ >= LogLevel::DEBUG) {
                std::cout << "[SUCCESS] depth=" << backtrackDepth_ << " cell=(" << pos.row + 1 << ", " << pos.col + 1 
                          << ") value=" << val << " ✓\n";
            }
            return true;
        }
        
        // Show visual update for backtrack
        if (visualMode_) {
            std::string action = "BACKTRACK depth=" + std::to_string(backtrackDepth_ - 1) + 
                               " (remaining: " + std::to_string(cell.domainSize - tryCount) + ")";
            showVisualBoard(action, pos.row, pos.col, 0);
        }
        
        // 백트래킹: 이 값은 실패했으므로 되돌아감
        if (logLevel_ >= LogLevel::INFO) {
            std::cout << "[BACKTRACK] depth=" << backtrackDepth_ - 1 << " cell=(" << pos.row + 1 << ", " << pos.col + 1 
                      << ") value=" << val << " ✗ (remaining: " << (cell.domainSize - tryCount) << ")\n";
        }
    }
    
    backtrackDepth_--;
    if (logLevel_ >= LogLevel::DEBUG) {
        std::cout << "[DEADEND] depth=" << backtrackDepth_ << " cell=(" << pos.row + 1 << ", " << pos.col + 1 
                  << ") all_" << tryCount << "_values_failed\n";
    }
    return false;
}

void Solver::findMRVCell(Position &pos) const {
    int n = puzzle_.size();
    int minDomain = n + 1;
    int bestRowScore = INT_MAX;
    int bestColScore = INT_MAX;
    pos.row = -1;
    pos.col = -1;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            const Cell &cell = puzzle_.grid()[r][c];
            if (cell.value != 0) {
                continue;
            }
            int domainSize = cell.domainSize;
            int rScore = rowScore(r);
            int cScore = colScore(c);
            bool better = false;
            if (domainSize < minDomain) {
                better = true;
            } else if (domainSize == minDomain) {
                if (rScore < bestRowScore) {
                    better = true;
                } else if (rScore == bestRowScore && cScore < bestColScore) {
                    better = true;
                }
            }
            if (better) {
                minDomain = domainSize;
                bestRowScore = rScore;
                bestColScore = cScore;
                pos.row = r;
                pos.col = c;
            }
        }
    }
}

int Solver::rowScore(int row) const {
    int n = puzzle_.size();
    int best = n + 1;
    int left = puzzle_.clues()[2 * n + row];
    int right = puzzle_.clues()[3 * n + row];
    if (left > 0 && left < best) {
        best = left;
    }
    if (right > 0 && right < best) {
        best = right;
    }
    return best;
}

int Solver::colScore(int col) const {
    int n = puzzle_.size();
    int best = n + 1;
    int top = puzzle_.clues()[col];
    int bottom = puzzle_.clues()[n + col];
    if (top > 0 && top < best) {
        best = top;
    }
    if (bottom > 0 && bottom < best) {
        best = bottom;
    }
    return best;
}

bool Solver::validateSolution() const {
    int n = puzzle_.size();
    for (int r = 0; r < n; ++r) {
        std::vector<bool> seen(static_cast<std::size_t>(n + 1), false);
        for (int c = 0; c < n; ++c) {
            int val = puzzle_.grid()[r][c].value;
            if (val < 1 || val > n || seen[static_cast<std::size_t>(val)]) {
                return false;
            }
            seen[static_cast<std::size_t>(val)] = true;
        }
    }
    for (int c = 0; c < n; ++c) {
        std::vector<bool> seen(static_cast<std::size_t>(n + 1), false);
        for (int r = 0; r < n; ++r) {
            int val = puzzle_.grid()[r][c].value;
            if (val < 1 || val > n || seen[static_cast<std::size_t>(val)]) {
                return false;
            }
            seen[static_cast<std::size_t>(val)] = true;
        }
    }
    for (int i = 0; i < n; ++i) {
        for (int dir = 0; dir < 4; ++dir) {
            if (!checkClue(i, dir)) {
                return false;
            }
        }
    }
    return true;
}

bool Solver::checkClue(int index, int dir) const {
    int n = puzzle_.size();
    std::vector<int> line(static_cast<std::size_t>(n));
    int clueIndex;
    if (dir == 0) {
        clueIndex = index;
        for (int k = 0; k < n; ++k) {
            line[static_cast<std::size_t>(k)] = puzzle_.grid()[k][index].value;
        }
    } else if (dir == 1) {
        clueIndex = n + index;
        for (int k = 0; k < n; ++k) {
            line[static_cast<std::size_t>(k)] = puzzle_.grid()[n - 1 - k][index].value;
        }
    } else if (dir == 2) {
        clueIndex = 2 * n + index;
        for (int k = 0; k < n; ++k) {
            line[static_cast<std::size_t>(k)] = puzzle_.grid()[index][k].value;
        }
    } else {
        clueIndex = 3 * n + index;
        for (int k = 0; k < n; ++k) {
            line[static_cast<std::size_t>(k)] = puzzle_.grid()[index][n - 1 - k].value;
        }
    }
    int clue = puzzle_.clues()[clueIndex];
    if (clue == 0) {
        return true;
    }
    return visibleLine(line) == clue;
}

int Solver::visibleLine(const std::vector<int> &line) const {
    int maxSeen = 0;
    int count = 0;
    for (int val : line) {
        if (val == 0) {
            return 0;
        }
        if (val > maxSeen) {
            maxSeen = val;
            ++count;
        }
    }
    return count;
}

} // namespace sky
