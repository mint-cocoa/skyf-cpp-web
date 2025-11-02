#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>
#include <iosfwd>

namespace sky {

constexpr int kMaxN = 15;

struct Cell {
    int value = 0;
    std::array<bool, kMaxN + 1> domain{};
    int domainSize = 0;
    bool loggedValue = false;
};

class Puzzle {
public:
    Puzzle() = default;
    explicit Puzzle(int n);

    static Puzzle fromClueString(const std::string &input);

    int size() const { return n_; }
    const std::vector<int> &clues() const { return clues_; }
    std::vector<int> &clues() { return clues_; }

    const std::vector<std::vector<Cell>> &grid() const { return grid_; }
    std::vector<std::vector<Cell>> &grid() { return grid_; }

    void print(std::ostream &out) const;
    bool matchesClues() const;
    void printVisual(std::ostream &out) const;

private:
    int n_ = 0;
    std::vector<std::vector<Cell>> grid_;
    std::vector<int> clues_;
};

} // namespace sky
