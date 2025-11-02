#include "Puzzle.hpp"
#include "Solver.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    bool visual = false;
    std::string clue_string;

    if (args.empty()) {
        std::cerr << "Usage: " << argv[0] << " [--visual] <clue_string>" << std::endl;
        return 1;
    }

    for (const auto& arg : args) {
        if (arg == "--visual") {
            visual = true;
        } else {
            clue_string = arg;
        }
    }

    if (clue_string.empty()) {
        std::cerr << "Error: No clue string provided." << std::endl;
        return 1;
    }

    try {
        sky::Puzzle puzzle = sky::Puzzle::fromClueString(clue_string);
        sky::Solver solver(puzzle);
        if (!solver.solve()) {
            std::cerr << "Error: Solver failed to find a solution." << std::endl;
            return 1;
        }
        if (!puzzle.matchesClues()) {
            std::cerr << "Error: Solution does not match clues." << std::endl;
            return 1;
        }

        if (visual) {
            puzzle.printVisual(std::cout);
        } else {
            puzzle.print(std::cout);
        }
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
