#include "Puzzle.hpp"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <stdexcept>

namespace sky {

Puzzle::Puzzle(int n) : n_(n), grid_(n, std::vector<Cell>(n)), clues_(4 * n, 0) {
    for (int r = 0; r < n_; ++r) {
        for (int c = 0; c < n_; ++c) {
            Cell &cell = grid_[r][c];
            cell.value = 0;
            cell.domain.fill(false);
            cell.domainSize = n_;
            for (int v = 1; v <= n_; ++v) {
                cell.domain[v] = true;
            }
            cell.loggedValue = false;
        }
    }
}

Puzzle Puzzle::fromClueString(const std::string &input) {
    std::vector<int> numbers;
    const std::size_t len = input.size();
    std::size_t idx = 0;
    while (idx < len) {
        while (idx < len && std::isspace(static_cast<unsigned char>(input[idx]))) {
            ++idx;
        }
        if (idx >= len) {
            break;
        }
        if (!std::isdigit(static_cast<unsigned char>(input[idx]))) {
            throw std::runtime_error("invalid character");
        }
        int value = 0;
        bool seen = false;
        while (idx < len && std::isdigit(static_cast<unsigned char>(input[idx]))) {
            seen = true;
            value = value * 10 + (input[idx] - '0');
            if (value > kMaxN) {
                throw std::runtime_error("value out of range");
            }
            ++idx;
        }
        if (!seen) {
            throw std::runtime_error("missing digit");
        }
        numbers.push_back(value);
        if (numbers.size() > static_cast<std::size_t>(4 * kMaxN)) {
            throw std::runtime_error("too many clues");
        }
    }
    if (numbers.empty() || numbers.size() % 4 != 0) {
        throw std::runtime_error("bad clue count");
    }
    int n = static_cast<int>(numbers.size() / 4);
    if (n < 1 || n > kMaxN) {
        throw std::runtime_error("board size out of range");
    }
    Puzzle puzzle(n);
    for (std::size_t i = 0; i < numbers.size(); ++i) {
        int v = numbers[i];
        if (v < 1 || v > n) {
            throw std::runtime_error("clue value out of range");
        }
        puzzle.clues()[static_cast<int>(i)] = v;
    }
    return puzzle;
}

void Puzzle::print(std::ostream &out) const {
    for (int r = 0; r < n_; ++r) {
        for (int c = 0; c < n_; ++c) {
            out << grid_[r][c].value;
            if (c + 1 < n_) {
                out << ' ';
            }
        }
        out << '\n';
    }
}

bool Puzzle::matchesClues() const {
    if (n_ <= 0 || static_cast<int>(clues_.size()) != 4 * n_) {
        return false;
    }
    auto visible_count = [this](auto getter) -> int {
        int tallest = 0;
        int visible = 0;
        for (int i = 0; i < n_; ++i) {
            int val = getter(i);
            if (val < 1 || val > n_) {
                return -1;
            }
            if (val > tallest) {
                tallest = val;
                ++visible;
            }
        }
        return visible;
    };

    for (int r = 0; r < n_; ++r) {
        for (int c = 0; c < n_; ++c) {
            int val = grid_[r][c].value;
            if (val < 1 || val > n_) {
                return false;
            }
        }
    }

    for (int c = 0; c < n_; ++c) {
        int clue = clues_[c];
        if (clue != 0) {
            int count = visible_count([&](int idx) { return grid_[idx][c].value; });
            if (count != clue) {
                return false;
            }
        }
    }
    for (int c = 0; c < n_; ++c) {
        int clue = clues_[n_ + c];
        if (clue != 0) {
            int count = visible_count([&](int idx) { return grid_[n_ - 1 - idx][c].value; });
            if (count != clue) {
                return false;
            }
        }
    }
    for (int r = 0; r < n_; ++r) {
        int clue = clues_[2 * n_ + r];
        if (clue != 0) {
            int count = visible_count([&](int idx) { return grid_[r][idx].value; });
            if (count != clue) {
                return false;
            }
        }
    }
    for (int r = 0; r < n_; ++r) {
        int clue = clues_[3 * n_ + r];
        if (clue != 0) {
            int count = visible_count([&](int idx) { return grid_[r][n_ - 1 - idx].value; });
            if (count != clue) {
                return false;
            }
        }
    }
    return true;
}

void Puzzle::printVisual(std::ostream &out) const {
    if (n_ <= 0) {
        out << "[empty puzzle]\n";
        return;
    }

    // Top clues
    out << "  ";
    for (int c = 0; c < n_; ++c) {
        out << " " << clues_[c] << " ";
    }
    out << "  \n";

    // Top border
    out << " +";
    for (int c = 0; c < n_; ++c) {
        out << "---";
    }
    out << "-+\n";

    for (int r = 0; r < n_; ++r) {
        // Left clue
        out << clues_[2 * n_ + r] << "|";
        for (int c = 0; c < n_; ++c) {
            const int val = grid_[r][c].value;
            if (val == 0) {
                out << " . ";
            } else {
                out << " " << val << " ";
            }
        }
        // Right clue
        out << "|" << clues_[3 * n_ + r] << "\n";
    }

    // Bottom border
    out << " +";
    for (int c = 0; c < n_; ++c) {
        out << "---";
    }
    out << "-+\n";

    // Bottom clues
    out << "  ";
    for (int c = 0; c < n_; ++c) {
        out << " " << clues_[n_ + c] << " ";
    }
    out << "  \n";
}

} // namespace sky
