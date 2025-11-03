# Skyscraper Puzzle Solver (C++)

High-performance C++ implementation of a Skyscraper puzzle solver using constraint propagation and backtracking with MRV (Minimum Remaining Values) heuristic.

## Features

- ✨ **Fast solving** with constraint propagation
- 🎯 **MRV heuristic** for intelligent backtracking
- 📊 **Pattern caching** for optimization
- 📝 **Configurable logging levels** (none, error, warning, info, debug, verbose)
- 🎬 **Real-time animation mode** to watch the solver work
- 🖼️ **Visual output** with nice borders
- 🔧 **Flexible command-line interface**

## Quick Start

### Build
```bash
make
```

### Basic Usage
```bash
# Solve a puzzle (compact output)
./sky_solver "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Visual output
./sky_solver --visual "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Watch it solve (animated)
./sky_solver --animate "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

## Command-Line Options

```bash
./sky_solver [OPTIONS] <clue_string>
```

### Options:

- `--visual` - Show final result in visual format with borders
- `--animate` - Real-time animation of solving process
- `--delay=MS` - Animation delay in milliseconds (default: 100)
- `--log=LEVEL` - Set logging level: none, error, warning, info, debug, verbose

### Examples:

```bash
# Quiet mode (fastest)
./sky_solver --log=none "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Show major steps
./sky_solver --log=info "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Debug mode with details
./sky_solver --log=debug "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Slow animation for learning
./sky_solver --animate --delay=500 "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Fast animation, no logs
./sky_solver --animate --delay=50 --log=none "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

## Clue String Format

Clues are provided as a space-separated string in this order:
1. Top clues (left to right)
2. Bottom clues (left to right)
3. Left clues (top to bottom)
4. Right clues (top to bottom)

**Example for 4×4 puzzle:**
```
"2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
 └─top─┘  └─bottom┘ └─left┘ └─right┘
```

## Features in Detail

### 🎬 Animation Mode

Watch the solver work in real-time with `--animate`:

```bash
./sky_solver --animate --delay=200 "puzzle_string"
```

Shows:
- Live board updates
- Current action (SET, TRY, BACKTRACK, SUCCESS)
- Cell being modified
- Backtracking depth

**See [VISUAL_MODE.md](VISUAL_MODE.md) for details.**

### 📝 Logging Levels

Control output verbosity with `--log=LEVEL`:

| Level | Output | Use Case |
|-------|--------|----------|
| `none` | Nothing | Performance benchmarks |
| `error` | Errors only | Debugging failures |
| `info` | Major steps | Default, good overview |
| `debug` | Detailed steps | Algorithm analysis |
| `verbose` | Everything | Deep debugging |

**See [LOG_LEVELS.md](LOG_LEVELS.md) for details.**

## Algorithm

1. **Initial Propagation**
   - Apply simple clue rules (clue=1, clue=N)
   - Propagate constraints

2. **Constraint Propagation**
   - Remove impossible values from domains
   - Force values when domain size = 1
   - Check visibility constraints

3. **Pattern Caching**
   - Cache valid patterns for lines
   - Prune invalid combinations early

4. **Backtracking with MRV**
   - Choose cell with Minimum Remaining Values
   - Try values in order
   - Backtrack on conflicts

## Performance

Typical solve times (on modern CPU):

| Puzzle Size | Time |
|-------------|------|
| 4×4 | < 1ms |
| 5×5 | < 5ms |
| 6×6 | < 20ms |
| 7×7 | < 100ms |
| 8×8 | < 500ms |
| 9×9 | 1-5s (varies) |

*Note: Times with `--log=none` for maximum performance*

## Building

### Requirements
- C++17 compatible compiler (g++, clang++)
- Make

### Compile
```bash
make
```

### Clean
```bash
make clean
```

## Project Structure

```
cpp/
├── include/
│   ├── Puzzle.hpp          # Puzzle data structure
│   ├── Solver.hpp          # Main solver
│   └── PatternCache.hpp    # Pattern caching
├── src/
│   ├── main.cpp            # Entry point
│   ├── Puzzle.cpp          # Puzzle implementation
│   ├── Solver.cpp          # Solver implementation
│   └── PatternCache.cpp    # Caching implementation
├── Makefile
├── LOG_LEVELS.md           # Logging documentation
├── VISUAL_MODE.md          # Animation documentation
└── README.md               # This file
```

## Testing

### Test Script
```bash
# Run basic tests
./test_log_levels.sh
```

### Manual Testing
```bash
# Easy puzzle
./sky_solver --animate "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"

# Medium puzzle (6×6)
./sky_solver --log=info "4 3 4 4 4 2  1 3 2 3 3 4  2 5 4 1 5 3  3 5 2 3 4 4  3 3 2 1 3 2  4 2 3 3 3 3"

# Large puzzle (11×11)
python3 gen.py 11 | xargs ./sky_solver --log=info
```

## Integration

### Python Integration
```python
import subprocess

def solve_puzzle(clue_string, visual=False, animate=False):
    cmd = ["./sky_solver", "--log=none"]
    if animate:
        cmd.append("--animate")
    elif visual:
        cmd.append("--visual")
    cmd.append(clue_string)
    
    result = subprocess.run(cmd, capture_output=True, text=True)
    return result.stdout
```

### WebSocket Server
See `../web/server_ws.py` for WebSocket integration example.

## Troubleshooting

### Animation doesn't work
- Ensure terminal supports ANSI escape codes
- Try a different terminal emulator
- Use `--visual` instead for static output

### Solver is slow
- Use `--log=none` for maximum speed
- Check puzzle is valid
- Large puzzles (>9×9) may take longer

### Compilation errors
- Ensure C++17 support: `g++ --version`
- Update compiler if needed
- Check all source files are present

## Contributing

Feel free to submit issues or pull requests!

## License

[Your License Here]

## See Also

- [LOG_LEVELS.md](LOG_LEVELS.md) - Detailed logging documentation
- [VISUAL_MODE.md](VISUAL_MODE.md) - Animation mode documentation
- `../web/` - Web interface with visualization
- `../docs/` - Algorithm documentation
