#include "Puzzle.hpp"
#include "Solver.hpp"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    bool visualOutput = false;  // Visual output format
    bool animateMode = false;   // Animated solving mode
    int animationDelay = 100;   // Animation delay in milliseconds
    std::string clue_string;
    sky::LogLevel logLevel = sky::LogLevel::INFO;  // Default log level

    if (args.empty()) {
        std::cerr << "Usage: " << argv[0] << " [OPTIONS] <clue_string>" << std::endl;
        std::cerr << "Options:" << std::endl;
        std::cerr << "  --visual            Show final result in visual format" << std::endl;
        std::cerr << "  --animate           Show solving process with animated board updates" << std::endl;
        std::cerr << "  --delay=MS          Animation delay in milliseconds (default: 100)" << std::endl;
        std::cerr << "  --log=LEVEL         Set log level: none, error, warning, info, debug, verbose" << std::endl;
        return 1;
    }

    for (const auto& arg : args) {
        if (arg == "--visual") {
            visualOutput = true;
        } else if (arg == "--animate") {
            animateMode = true;
            visualOutput = true;  // Animation implies visual output
        } else if (arg.rfind("--delay=", 0) == 0) {
            try {
                animationDelay = std::stoi(arg.substr(8));
                if (animationDelay < 0) animationDelay = 0;
            } catch (...) {
                std::cerr << "Invalid delay value: " << arg.substr(8) << std::endl;
                return 1;
            }
        } else if (arg.rfind("--log=", 0) == 0) {
            std::string level = arg.substr(6);
            if (level == "none" || level == "NONE" || level == "0") {
                logLevel = sky::LogLevel::NONE;
            } else if (level == "error" || level == "ERROR" || level == "1") {
                logLevel = sky::LogLevel::ERROR;
            } else if (level == "warning" || level == "WARNING" || level == "2") {
                logLevel = sky::LogLevel::WARNING;
            } else if (level == "info" || level == "INFO" || level == "3") {
                logLevel = sky::LogLevel::INFO;
            } else if (level == "debug" || level == "DEBUG" || level == "4") {
                logLevel = sky::LogLevel::DEBUG;
            } else if (level == "verbose" || level == "VERBOSE" || level == "5") {
                logLevel = sky::LogLevel::VERBOSE;
            } else {
                std::cerr << "Unknown log level: " << level << std::endl;
                return 1;
            }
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
        solver.setLogLevel(logLevel);
        
        // Configure visual/animation mode
        if (animateMode) {
            solver.setVisualMode(true);
            solver.setAnimationDelay(animationDelay);
        }
        
        if (!solver.solve()) {
            std::cerr << "Error: Solver failed to find a solution." << std::endl;
            return 1;
        }
        if (!puzzle.matchesClues()) {
            std::cerr << "Error: Solution does not match clues." << std::endl;
            return 1;
        }

        // Show final result
        if (visualOutput) {
            if (animateMode) {
                std::cout << "\n╔════════════════════════════════════════╗\n";
                std::cout << "║         PUZZLE SOLVED! ✓               ║\n";
                std::cout << "╚════════════════════════════════════════╝\n\n";
            }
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
