#!/bin/bash
# Test script for different log levels

PUZZLE="2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

echo "========================================="
echo "Skyscraper Solver - Log Level Examples"
echo "========================================="
echo ""

echo "1. --log=none (Quiet mode)"
echo "-------------------------------------------"
./sky_solver --log=none "$PUZZLE"
echo ""

echo "2. --log=info (Default - Shows major steps)"
echo "-------------------------------------------"
./sky_solver --log=info "$PUZZLE" | head -10
echo "... (more lines) ..."
echo ""

echo "3. --log=debug (Detailed - Shows deductions)"
echo "-------------------------------------------"
./sky_solver --log=debug "$PUZZLE" | head -15
echo "... (more lines) ..."
echo ""

echo "Done! For full verbose output, try:"
echo "  ./sky_solver --log=verbose \"$PUZZLE\" | less"
