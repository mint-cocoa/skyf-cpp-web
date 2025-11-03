# Logging Levels in Skyscraper Solver

The C++ solver now supports configurable logging levels to control the amount of output during solving.

## Usage

```bash
./sky_solver [--visual] [--log=LEVEL] <clue_string>
```

## Log Levels

### `--log=none` (0)
No logging output at all. Only shows the final solution.

**Example:**
```bash
./sky_solver --log=none "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

**Output:** Just the solved grid.

---

### `--log=error` (1)
Only shows errors and conflicts during solving.

**Shows:**
- `[REJECT]` - Value not in domain
- `[CONFLICT]` - Constraint violations
- `[ERROR]` - Internal errors
- `[EMPTY_DOMAIN]` - Cell has no valid values

**Use case:** Debugging failed puzzles

---

### `--log=warning` (2)
Errors plus warnings (currently same as error level).

---

### `--log=info` (3) - **DEFAULT**
Shows major solving steps including value assignments and backtracking.

**Shows:**
- `[SET]` - Cell value assignments
- `[BACKTRACK]` - Backtracking when a value fails
- `[COMPLETE]` - Successful completion
- All ERROR level messages

**Use case:** Understanding the solving flow without too much detail

**Example:**
```bash
./sky_solver --log=info "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

**Output:**
```
[SET] cell (4, 1) = 4
[SET] cell (4, 4) = 1
[SET] cell (4, 2) = 3
...
[COMPLETE] All cells filled successfully!
```

---

### `--log=debug` (4)
Detailed information including logical deductions and forced assignments.

**Shows:**
- All INFO level messages
- `[FORCED]` - Cell has only one possible value
- `[deduce]` - Logical deductions
- `[DEPTH]` - Backtracking depth and domain options
- `[TRY]` - Attempting specific values
- `[SUCCESS]` - Successful value assignment
- `[PRUNED]` - Branch pruned due to empty domain
- `[DEADEND]` - All values tried and failed

**Use case:** Detailed algorithm analysis, understanding constraint propagation

**Example:**
```bash
./sky_solver --log=debug "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

---

### `--log=verbose` (5)
Maximum detail including domain changes and board states.

**Shows:**
- All DEBUG level messages
- `[DOMAIN_REDUCE]` - Values removed from cell domains
- `[REMOVE]` - Individual value removals
- `[board]` - Visual board state after each change

**Use case:** Deep debugging, understanding every constraint propagation step

**Example:**
```bash
./sky_solver --log=verbose "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4" | less
```

**Warning:** This generates A LOT of output. Pipe to `less` or save to file.

---

## Numeric Log Levels

You can also use numeric values (0-5):

```bash
./sky_solver --log=0 "..."  # none
./sky_solver --log=1 "..."  # error
./sky_solver --log=2 "..."  # warning
./sky_solver --log=3 "..."  # info (default)
./sky_solver --log=4 "..."  # debug
./sky_solver --log=5 "..."  # verbose
```

## Combining with --visual

The `--visual` flag shows the final solved grid in a visual format with borders. It can be combined with any log level:

```bash
./sky_solver --log=none --visual "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

## Performance Considerations

- `--log=none` or `--log=error`: Fastest, minimal overhead
- `--log=info`: Small overhead, good for most uses
- `--log=debug`: Noticeable overhead due to frequent logging
- `--log=verbose`: Significant overhead, can slow down solving by 2-5x

For performance benchmarking, use `--log=none`.

## Examples

### Quick solve with no output:
```bash
./sky_solver --log=none "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### Standard solving with progress:
```bash
./sky_solver "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
# Or explicitly:
./sky_solver --log=info "2 3 1 2  1 2 3 3  2 4 2 1  2 1 2 4"
```

### Debug a difficult puzzle:
```bash
./sky_solver --log=debug "4 3 4 4 4 2 1 3 2 3 3  4 2 5 4 1 5 3 3 5 2 3  4 4 3 3 2 1 3 2 4 2 3  3 3 3 4 3 4 4 1 2 4 3"
```

### Save verbose output to file:
```bash
./sky_solver --log=verbose "..." > solve.log 2>&1
```
