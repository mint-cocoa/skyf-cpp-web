# Visual Animation Mode

The Skyscraper Solver now supports real-time visual animation of the solving process!

## Quick Start

### Basic Visual Output
Show the final solved puzzle in a nice visual format:
```bash
./sky_solver --visual "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

**Output:**
```
   2  3  1  2   
 +-------------+
2| 3  1  4  2 |2
4| 1  2  3  4 |1
2| 2  4  1  3 |2
1| 4  3  2  1 |4
 +-------------+
   1  2  3  3
```

### Animated Solving
Watch the solver work in real-time:
```bash
./sky_solver --animate "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

This will show each step as the solver fills in the grid, with animated board updates!

## Options

### `--visual`
Shows the final solved puzzle in a visual format with borders and clues.

**Example:**
```bash
./sky_solver --visual "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

---

### `--animate`
Enables real-time animation mode. The screen will update as the solver:
- Sets cell values
- Tries different values (during backtracking)
- Backtracks when a value fails
- Succeeds at finding solutions

**Example:**
```bash
./sky_solver --animate "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

**Display includes:**
- Action being performed (SET, TRY, BACKTRACK, SUCCESS)
- Current cell being modified
- Backtracking depth
- Live board state

---

### `--delay=MS`
Controls the animation speed (in milliseconds between updates).

**Default:** 100ms

**Examples:**
```bash
# Slow animation (500ms delay)
./sky_solver --animate --delay=500 "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Fast animation (50ms delay)
./sky_solver --animate --delay=50 "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Very fast (10ms delay)
./sky_solver --animate --delay=10 "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# No delay (as fast as possible)
./sky_solver --animate --delay=0 "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

**Speed Guide:**
- `--delay=500` - Slow, easy to follow each step
- `--delay=100` - Default, good balance
- `--delay=50` - Fast, but still visible
- `--delay=10` - Very fast
- `--delay=0` - Maximum speed (still shows updates)

---

## Combining Options

### Animation with Logging
```bash
# See both visual updates and log messages
./sky_solver --animate --delay=200 --log=info "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### Quiet Animation
Show only the board updates without any log messages:
```bash
./sky_solver --animate --log=none "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### Debug with Visual
See detailed logs with visual updates:
```bash
./sky_solver --animate --delay=300 --log=debug "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

---

## Visual Display Format

The animated display shows:

```
╔════════════════════════════════════════╗
║  Skyscraper Solver - Visual Mode      ║
╠════════════════════════════════════════╣
║ Action: SET cell (4, 1) = 4            ║
║ Cell: (4, 1) = 4                       ║
║ Depth: 0                               ║
╚════════════════════════════════════════╝

   2  3  1  2   
 +-------------+
2| .  .  .  . |2
4| .  .  .  . |1
2| .  .  .  . |2
1| 4  .  .  . |4
 +-------------+
   1  2  3  3   
```

**Elements:**
- **Action**: What the solver is doing (SET, TRY, BACKTRACK, SUCCESS)
- **Cell**: Which cell is being modified
- **Depth**: Current backtracking depth
- **Board**: Live state of the puzzle

---

## Use Cases

### Learning & Teaching
Watch how the constraint propagation algorithm works:
```bash
./sky_solver --animate --delay=500 --log=debug "puzzle_string"
```

### Performance Testing
Benchmark without visual overhead:
```bash
./sky_solver --log=none "puzzle_string"
```

### Debugging Puzzles
See where the solver gets stuck:
```bash
./sky_solver --animate --delay=100 --log=info "difficult_puzzle"
```

### Presentations
Slow animation with explanatory logs:
```bash
./sky_solver --animate --delay=800 --log=debug "puzzle_string"
```

---

## Performance Notes

- `--visual` alone: No performance impact
- `--animate`: Small overhead due to screen updates
- `--animate --delay=0`: Fastest animation, minimal overhead
- `--animate --delay=500`: Slower due to sleep intervals

For maximum performance, omit both `--visual` and `--animate`.

---

## Examples

### 1. Quick Solve with Visual Result
```bash
./sky_solver --visual "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### 2. Watch Solver Work (Default Speed)
```bash
./sky_solver --animate "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### 3. Slow Motion Analysis
```bash
./sky_solver --animate --delay=1000 --log=debug "4 3 4 4 4 2 1 3 2 3 3  4 2 5 4 1 5 3 3 5 2 3  4 4 3 3 2 1 3 2 4 2 3  3 3 3 4 3 4 4 1 2 4 3"
```

### 4. Fast Animation, Quiet Mode
```bash
./sky_solver --animate --delay=20 --log=none "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### 5. Normal Output (No Visual)
```bash
./sky_solver "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

---

## Tips

1. **For Learning**: Use `--delay=500` or higher to follow each step
2. **For Debugging**: Combine `--animate` with `--log=debug`
3. **For Performance**: Use `--log=none` (no `--animate`)
4. **For Presentations**: Use `--delay=800` with nice borders
5. **Terminal Size**: Make sure your terminal is large enough to display the board

---

## Terminal Requirements

The animation uses ANSI escape codes for screen clearing. Works on:
- Linux terminals
- macOS Terminal
- Windows Terminal
- WSL
- Most modern terminal emulators

May not work correctly on:
- Very old terminals without ANSI support
- Some minimal terminals
