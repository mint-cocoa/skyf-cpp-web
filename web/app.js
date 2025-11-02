/**
 * Main Application
 */

class SkyscraperApp {
    constructor() {
        this.n = 6;
        this.puzzle = null;
        this.solution = null;
        this.userGrid = null;
        this.selectedCell = null;
        this.startTime = null;
        this.timerInterval = null;
        this.websocket = null;
        this.useWebSocket = true;
        this.currentStepCount = 0;
        this.backtrackCount = 0;
        this.solvingMode = false;
        this.lastChangedCell = null;

        this.initElements();
        this.initWebSocket();
        this.attachEventListeners();
        this.generatePuzzle();
    }

    initElements() {
        this.sizeSelect = document.getElementById('size-select');
        this.generateBtn = document.getElementById('generate-btn');
        this.solveBtn = document.getElementById('solve-btn');
        this.clearBtn = document.getElementById('clear-btn');
        this.validateBtn = document.getElementById('validate-btn');
        this.showSolutionCheckbox = document.getElementById('show-solution');
        this.autoCheckCheckbox = document.getElementById('auto-check');
        this.exportBtn = document.getElementById('export-btn');
        this.importBtn = document.getElementById('import-btn');
        this.hintBtn = document.getElementById('hint-btn');
        this.toggleLogsBtn = document.getElementById('toggle-logs-btn');
        this.closeLogsBtn = document.getElementById('close-logs-btn');
        this.puzzleGrid = document.getElementById('puzzle-grid');
        this.statusMessage = document.getElementById('status-message');
        this.timerDisplay = document.getElementById('timer');
        this.modal = document.getElementById('modal');
        this.modalClose = document.querySelector('.close');
        this.puzzleDataTextarea = document.getElementById('puzzle-data');
        this.copyBtn = document.getElementById('copy-btn');
        this.solverLogs = document.getElementById('solver-logs');
        this.logsContent = document.getElementById('logs-content');
        this.solvingOverlay = document.getElementById('solving-overlay');
        this.currentBoard = document.getElementById('current-board');
        this.solvingLog = document.getElementById('solving-log');
        this.stepCount = document.getElementById('step-count');
    }

    initWebSocket() {
        try {
            // Use current host (localhost or actual IP)
            const wsHost = window.location.hostname;
            const wsUrl = `ws://${wsHost}:8081`;
            
            this.websocket = new WebSocket(wsUrl);
            
            this.websocket.onopen = () => {
                console.log('✓ WebSocket connected:', wsUrl);
                this.useWebSocket = true;
            };
            
            this.websocket.onerror = (error) => {
                console.log('⚠ WebSocket connection failed, using HTTP API:', error);
                this.useWebSocket = false;
            };
            
            this.websocket.onclose = () => {
                console.log('WebSocket connection closed');
                this.useWebSocket = false;
            };
            
            this.websocket.onmessage = (event) => {
                this.handleWebSocketMessage(event.data);
            };
        } catch (error) {
            console.log('WebSocket initialization failed:', error);
            this.useWebSocket = false;
        }
    }

    handleWebSocketMessage(data) {
        try {
            const message = JSON.parse(data);
            
            switch (message.type) {
                case 'start':
                    // Start solving - activate animation mode
                    this.solvingMode = true;
                    this.currentStepCount = 0;
                    this.backtrackCount = 0;
                    this.renderGrid();
                    break;
                
                case 'set':
                    // Grid update - set value
                    if (message.grid) {
                        this.userGrid = message.grid.map(row => [...row]);
                        this.currentStepCount = message.step || 0;
                        
                        // Highlight changed cell (green)
                        this.lastChangedCell = {
                            row: message.row,
                            col: message.col,
                            value: message.value,
                            type: 'set'
                        };
                        
                        this.renderGrid();
                        
                        this.showStatus(
                            `🔍 Solving... (${this.currentStepCount} steps) - SET (${message.row + 1}, ${message.col + 1}) = ${message.value}`,
                            'info'
                        );
                    }
                    break;
                
                case 'backtrack':
                    // Backtracking - remove value
                    if (message.grid) {
                        this.userGrid = message.grid.map(row => [...row]);
                        this.backtrackCount = message.backtrack || 0;
                        
                        // Highlight backtracked cell (red)
                        this.lastChangedCell = {
                            row: message.row,
                            col: message.col,
                            value: 0,
                            oldValue: message.oldValue,
                            type: 'backtrack'
                        };
                        
                        this.renderGrid();
                        
                        this.showStatus(
                            `⏪ Backtracking... (${this.currentStepCount} steps, ${this.backtrackCount} backtracks) - UNSET (${message.row + 1}, ${message.col + 1})`,
                            'warning'
                        );
                    }
                    break;
                
                case 'deduce':
                    // Deduction
                    if (message.grid) {
                        this.userGrid = message.grid.map(row => [...row]);
                        
                        // Highlight deduced cell (blue)
                        this.lastChangedCell = {
                            row: message.row,
                            col: message.col,
                            value: message.value,
                            type: 'deduce'
                        };
                        
                        this.renderGrid();
                        
                        this.showStatus(
                            `Deducing... (${this.currentStepCount} steps) - DEDUCE (${message.row + 1}, ${message.col + 1}) = ${message.value}`,
                            'info'
                        );
                    }
                    break;
                
                case 'try':
                    // Try value
                    this.showStatus(
                        `🎲 Try depth${message.depth} (${message.row + 1},${message.col + 1})=${message.value} [${message.attempt}/${message.total}]`,
                        'info'
                    );
                    break;
                
                case 'forced':
                    // Forced assignment (domain size 1)
                    if (message.grid) {
                        this.userGrid = message.grid.map(row => [...row]);
                        this.lastChangedCell = {
                            row: message.row,
                            col: message.col,
                            value: message.value,
                            type: 'forced'
                        };
                        this.renderGrid();
                    }
                    break;
                
                case 'domain_reduce':
                    // Domain reduction logging
                    break;
                
                case 'remove_value':
                    // Value removal logging
                    break;
                
                case 'depth':
                    // Backtracking depth - add to tree
                    this.addTreeNode(message);
                    break;
                
                case 'success':
                    // Success - update tree
                    this.updateTreeNode(message, 'success');
                    break;
                
                case 'backtrack':
                    // Backtracking - update tree
                    this.updateTreeNode(message, 'failed');
                    this.backtrackCount++;
                    break;
                
                case 'pruned':
                    // Pruning - update tree
                    this.updateTreeNode(message, 'pruned');
                    break;
                
                case 'deadend':
                    // Dead end - update tree
                    this.updateTreeNode(message, 'failed');
                    break;
                
                case 'conflict':
                    // Conflict
                    this.showStatus(`⚠️ Conflict: ${message.message}`, 'warning');
                    break;
                
                case 'complete':
                    this.solvingMode = false;
                    this.lastChangedCell = null;
                    
                    if (message.solved && message.grid) {
                        this.userGrid = message.grid;
                        this.renderGrid();
                        this.showStatus(
                            `✅ Puzzle solved! (${message.steps} steps, ${message.backtracks || 0} backtracks)`,
                            'success'
                        );
                        this.stopTimer();
                    } else {
                        this.showStatus('❌ ' + (message.error || 'Cannot solve puzzle'), 'error');
                    }
                    break;
                
                case 'error':
                    this.solvingMode = false;
                    this.showStatus('❌ Error: ' + message.message, 'error');
                    break;
            }
        } catch (error) {
            console.error('Message parsing error:', error);
        }
    }

    attachEventListeners() {
        this.sizeSelect.addEventListener('change', () => {
            this.n = parseInt(this.sizeSelect.value);
        });

        this.generateBtn.addEventListener('click', () => this.generatePuzzle());
        this.solveBtn.addEventListener('click', () => this.solvePuzzle());
        this.clearBtn.addEventListener('click', () => this.clearGrid());
        this.validateBtn.addEventListener('click', () => this.validatePuzzle());
        this.exportBtn.addEventListener('click', () => this.exportPuzzle());
        this.importBtn.addEventListener('click', () => this.importPuzzle());
        this.hintBtn.addEventListener('click', () => this.showHint());
        this.toggleLogsBtn.addEventListener('click', () => this.toggleLogs());
        this.closeLogsBtn.addEventListener('click', () => this.toggleLogs());

        this.showSolutionCheckbox.addEventListener('change', () => this.renderGrid());

        this.modalClose.addEventListener('click', () => {
            this.modal.style.display = 'none';
        });

        this.copyBtn.addEventListener('click', () => {
            this.puzzleDataTextarea.select();
            document.execCommand('copy');
            this.showStatus('Copied to clipboard!', 'success');
        });

        window.addEventListener('click', (e) => {
            if (e.target === this.modal) {
                this.modal.style.display = 'none';
            }
        });

        // Keyboard input
        document.addEventListener('keydown', (e) => {
            if (this.selectedCell) {
                const key = e.key;
                if (key >= '1' && key <= '9') {
                    const num = parseInt(key);
                    if (num <= this.n) {
                        this.setCellValue(this.selectedCell.row, this.selectedCell.col, num);
                    }
                } else if (key === 'Backspace' || key === 'Delete' || key === '0') {
                    this.setCellValue(this.selectedCell.row, this.selectedCell.col, 0);
                } else if (key === 'ArrowUp' || key === 'ArrowDown' || 
                           key === 'ArrowLeft' || key === 'ArrowRight') {
                    e.preventDefault();
                    this.moveSelection(key);
                }

                if (this.autoCheckCheckbox.checked) {
                    this.validatePuzzle(true);
                }
            }
        });
    }

    generatePuzzle() {
        this.showStatus('Generating puzzle...', 'info');
        
        setTimeout(() => {
            try {
                const generator = new PuzzleGenerator(this.n);
                this.puzzle = generator.generate();
                this.solution = this.puzzle.grid.map(row => [...row]);
                this.userGrid = Array(this.n).fill(null).map(() => Array(this.n).fill(0));
                
                this.renderGrid();
                this.showStatus(`${this.n}×${this.n} puzzle generated!`, 'success');
                this.startTimer();
            } catch (error) {
                this.showStatus('Puzzle generation failed: ' + error.message, 'error');
            }
        }, 100);
    }

    async solvePuzzle() {
        if (!this.puzzle) {
            this.showStatus('Please generate a puzzle first', 'error');
            return;
        }

        this.showStatus('Solving puzzle...', 'info');

        // Use WebSocket if available
        if (this.useWebSocket && this.websocket && this.websocket.readyState === WebSocket.OPEN) {
            try {
                this.websocket.send(JSON.stringify({
                    action: 'solve',
                    size: this.n,
                    clues: this.puzzle.clues
                }));
                return;
            } catch (error) {
                console.log('WebSocket send failed, falling back to HTTP:', error);
                this.useWebSocket = false;
            }
        }

        // HTTP API fallback
        try {
            const apiHost = window.location.hostname;
            const apiUrl = `http://${apiHost}:8080/api/solve`;
            
            const response = await fetch(apiUrl, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify({
                    size: this.n,
                    clues: this.puzzle.clues
                })
            });

            const result = await response.json();

            if (result.solved && result.grid) {
                this.userGrid = result.grid.map(row => [...row]);
                this.renderGrid();
                this.showStatus('✅ Puzzle solved!', 'success');
                this.stopTimer();
                
                if (result.logs) {
                    this.logsContent.textContent = result.logs;
                }
            } else {
                this.showStatus('Cannot solve puzzle: ' + (result.error || 'Unknown error'), 'error');
                
                if (result.logs) {
                    this.logsContent.textContent = result.logs;
                }
            }
        } catch (error) {
            // JavaScript solver fallback
            console.log('Server connection failed, using JavaScript solver:', error);
            this.showStatus('Solving with JavaScript solver... <span class="spinner"></span>', 'info');
            
            setTimeout(() => {
                const solver = new PuzzleSolver(this.n, this.puzzle.clues);
                const result = solver.solve();

                if (result.solved) {
                    this.userGrid = result.grid.map(row => [...row]);
                    this.renderGrid();
                    this.showStatus(
                        `✅ Puzzle solved! (${result.steps.toLocaleString()} steps, ${result.time.toFixed(3)}s)`,
                        'success'
                    );
                    this.stopTimer();
                } else {
                    this.showStatus('Cannot solve puzzle', 'error');
                }
            }, 100);
        }
    }

    clearGrid() {
        if (!this.puzzle) return;
        
        this.userGrid = Array(this.n).fill(null).map(() => Array(this.n).fill(0));
        this.renderGrid();
        this.showStatus('Grid cleared', 'info');
        this.startTimer();
    }

    validatePuzzle(silent = false) {
        if (!this.puzzle) return;

        const validator = new PuzzleValidator(this.n, this.userGrid, this.puzzle.clues);
        const result = validator.validate();

        if (!silent) {
            if (result.valid && result.complete) {
                this.showStatus('🎉 Perfect! Puzzle solved successfully!', 'success');
                this.stopTimer();
            } else if (result.complete) {
                this.showStatus(`❌ There are errors (clue errors: ${result.clueErrors.length})`, 'error');
            } else if (result.rowColErrors.length > 0) {
                this.showStatus(`⚠️ Duplicate numbers found (errors: ${result.rowColErrors.length})`, 'error');
            } else {
                this.showStatus('Puzzle not yet complete', 'info');
            }
        }

        this.highlightErrors(result);
        return result;
    }

    highlightErrors(result) {
        // Remove all error highlights
        document.querySelectorAll('.cell.error').forEach(cell => {
            cell.classList.remove('error');
        });

        // Highlight row/column errors
        result.rowColErrors.forEach(error => {
            const cell = document.querySelector(
                `.cell[data-row="${error.row}"][data-col="${error.col}"]`
            );
            if (cell) {
                cell.classList.add('error');
            }
        });
    }

    showHint() {
        if (!this.puzzle) {
            this.showStatus('Please generate a puzzle first', 'error');
            return;
        }

        const solver = new PuzzleSolver(this.n, this.puzzle.clues);
        const hint = solver.getHint(this.userGrid);

        if (hint) {
            this.selectedCell = { row: hint.row, col: hint.col };
            this.renderGrid();
            this.showStatus(`💡 Hint: (${hint.row + 1}, ${hint.col + 1}) → ${hint.reason}`, 'info');
        } else {
            this.showStatus('No clear hint available in current state', 'info');
        }
    }

    exportPuzzle() {
        if (!this.puzzle) {
            this.showStatus('Please generate a puzzle first', 'error');
            return;
        }

        const generator = new PuzzleGenerator(this.n);
        generator.grid = this.solution;
        generator.clues = this.puzzle.clues;

        const data = {
            size: this.n,
            clues: this.puzzle.clues,
            cluesLine: generator.exportClues(),
            solution: this.solution,
            userGrid: this.userGrid
        };

        this.puzzleDataTextarea.value = JSON.stringify(data, null, 2);
        this.modal.style.display = 'block';
    }

    importPuzzle() {
        // TODO: Implementation
        this.showStatus('Import feature coming soon', 'info');
    }

    toggleLogs() {
        if (this.solverLogs.style.display === 'none') {
            this.solverLogs.style.display = 'block';
            this.toggleLogsBtn.textContent = 'Hide Logs';
        } else {
            this.solverLogs.style.display = 'none';
            this.toggleLogsBtn.textContent = 'Show Logs';
        }
    }

    setCellValue(row, col, value) {
        this.userGrid[row][col] = value;
        this.renderGrid();
    }

    moveSelection(direction) {
        if (!this.selectedCell) return;

        let { row, col } = this.selectedCell;

        switch (direction) {
            case 'ArrowUp':
                row = Math.max(0, row - 1);
                break;
            case 'ArrowDown':
                row = Math.min(this.n - 1, row + 1);
                break;
            case 'ArrowLeft':
                col = Math.max(0, col - 1);
                break;
            case 'ArrowRight':
                col = Math.min(this.n - 1, col + 1);
                break;
        }

        this.selectedCell = { row, col };
        this.renderGrid();
    }

    renderGrid() {
        if (!this.puzzle) return;

        const showSolution = this.showSolutionCheckbox.checked;
        
        // Dynamically adjust cell size
        const maxDigits = this.n.toString().length;
        const cellSize = Math.max(40, 30 + maxDigits * 10);
        document.documentElement.style.setProperty('--cell-size', `${cellSize}px`);

        // Set grid-template-columns
        const cols = 2 + this.n;
        this.puzzleGrid.style.gridTemplateColumns = `repeat(${cols}, ${cellSize}px)`;
        this.puzzleGrid.innerHTML = '';

        // Top row (left corner + top clues + right corner)
        this.createCell('', 'clue corner');
        for (let col = 0; col < this.n; col++) {
            this.createCell(this.puzzle.clues.top[col], 'clue');
        }
        this.createCell('', 'clue corner');

        // Middle rows (left clue + grid + right clue)
        for (let row = 0; row < this.n; row++) {
            this.createCell(this.puzzle.clues.left[row], 'clue');

            for (let col = 0; col < this.n; col++) {
                const value = showSolution ? this.solution[row][col] : this.userGrid[row][col];
                const cell = this.createCell(
                    value || '',
                    'grid-cell' + 
                    (value ? ' filled' : '') +
                    (showSolution ? ' solution' : ' user-input') +
                    (this.solvingMode && this.lastChangedCell && 
                     this.lastChangedCell.row === row && 
                     this.lastChangedCell.col === col ? 
                        (this.lastChangedCell.type === 'backtrack' ? ' backtrack-highlight' :
                         this.lastChangedCell.type === 'deduce' ? ' deduce-highlight' :
                         ' solving-highlight') : '') +
                    (this.selectedCell && this.selectedCell.row === row && 
                     this.selectedCell.col === col ? ' selected' : '')
                );
                cell.dataset.row = row;
                cell.dataset.col = col;

                if (!showSolution) {
                    cell.addEventListener('click', () => {
                        this.selectedCell = { row, col };
                        this.renderGrid();
                    });
                }
            }

            this.createCell(this.puzzle.clues.right[row], 'clue');
        }

        // Bottom row (left corner + bottom clues + right corner)
        this.createCell('', 'clue corner');
        for (let col = 0; col < this.n; col++) {
            this.createCell(this.puzzle.clues.bottom[col], 'clue');
        }
        this.createCell('', 'clue corner');
    }

    createCell(content, className) {
        const cell = document.createElement('div');
        cell.className = 'cell ' + className;
        cell.textContent = content;
        this.puzzleGrid.appendChild(cell);
        return cell;
    }

    showStatus(message, type = 'info') {
        this.statusMessage.innerHTML = message;
        this.statusMessage.className = type;
    }

    startTimer() {
        this.stopTimer();
        this.startTime = Date.now();
        this.timerInterval = setInterval(() => {
            const elapsed = (Date.now() - this.startTime) / 1000;
            this.timerDisplay.textContent = `Time: ${elapsed.toFixed(3)}s`;
        }, 10);
    }

    stopTimer() {
        if (this.timerInterval) {
            clearInterval(this.timerInterval);
            this.timerInterval = null;
        }
    }
}

// Start app
document.addEventListener('DOMContentLoaded', () => {
    new SkyscraperApp();
});
