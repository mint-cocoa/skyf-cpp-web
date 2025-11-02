/**
 * 스카이스크래퍼 퍼즐 생성기
 */

class PuzzleGenerator {
    constructor(n) {
        this.n = n;
        this.grid = [];
        this.clues = { top: [], bottom: [], left: [], right: [] };
    }

    /**
     * 라틴 방진 생성 (백트래킹 사용)
     */
    generateLatinSquare() {
        this.grid = Array(this.n).fill(null).map(() => Array(this.n).fill(0));
        return this.solve(0);
    }

    solve(pos) {
        if (pos === this.n * this.n) {
            return true;
        }

        const row = Math.floor(pos / this.n);
        const col = pos % this.n;

        // 숫자를 랜덤 순서로 시도
        const numbers = this.shuffleArray([...Array(this.n).keys()].map(i => i + 1));

        for (const num of numbers) {
            if (this.isValid(row, col, num)) {
                this.grid[row][col] = num;
                if (this.solve(pos + 1)) {
                    return true;
                }
                this.grid[row][col] = 0;
            }
        }

        return false;
    }

    isValid(row, col, num) {
        // 같은 행에 num이 있는지 확인
        if (this.grid[row].includes(num)) {
            return false;
        }

        // 같은 열에 num이 있는지 확인
        for (let r = 0; r < this.n; r++) {
            if (this.grid[r][col] === num) {
                return false;
            }
        }

        return true;
    }

    /**
     * 배열을 랜덤하게 섞기
     */
    shuffleArray(array) {
        const result = [...array];
        for (let i = result.length - 1; i > 0; i--) {
            const j = Math.floor(Math.random() * (i + 1));
            [result[i], result[j]] = [result[j], result[i]];
        }
        return result;
    }

    /**
     * 한 방향에서 보이는 건물 수 계산
     */
    calculateVisibility(line) {
        let visible = 0;
        let maxHeight = 0;

        for (const height of line) {
            if (height > maxHeight) {
                visible++;
                maxHeight = height;
            }
        }

        return visible;
    }

    /**
     * 모든 방향의 visibility 계산
     */
    calculateAllVisibilities() {
        this.clues = { top: [], bottom: [], left: [], right: [] };

        // 상단 (각 열을 위에서 아래로)
        for (let col = 0; col < this.n; col++) {
            const line = [];
            for (let row = 0; row < this.n; row++) {
                line.push(this.grid[row][col]);
            }
            this.clues.top.push(this.calculateVisibility(line));
        }

        // 하단 (각 열을 아래에서 위로)
        for (let col = 0; col < this.n; col++) {
            const line = [];
            for (let row = this.n - 1; row >= 0; row--) {
                line.push(this.grid[row][col]);
            }
            this.clues.bottom.push(this.calculateVisibility(line));
        }

        // 왼쪽 (각 행을 왼쪽에서 오른쪽으로)
        for (let row = 0; row < this.n; row++) {
            this.clues.left.push(this.calculateVisibility(this.grid[row]));
        }

        // 오른쪽 (각 행을 오른쪽에서 왼쪽으로)
        for (let row = 0; row < this.n; row++) {
            const line = [...this.grid[row]].reverse();
            this.clues.right.push(this.calculateVisibility(line));
        }
    }

    /**
     * 퍼즐 생성
     */
    generate() {
        if (!this.generateLatinSquare()) {
            throw new Error('라틴 방진 생성 실패');
        }
        this.calculateAllVisibilities();
        return {
            grid: this.grid,
            clues: this.clues
        };
    }

    /**
     * 클루를 단일 라인 형식으로 내보내기
     */
    exportClues() {
        const line = [
            ...this.clues.top,
            ...this.clues.bottom,
            ...this.clues.left,
            ...this.clues.right
        ];
        return line.join(' ');
    }
}

/**
 * 퍼즐 검증기
 */
class PuzzleValidator {
    constructor(n, grid, clues) {
        this.n = n;
        this.grid = grid;
        this.clues = clues;
    }

    /**
     * 행과 열이 유효한지 검증 (1~N이 중복 없이 들어가는지)
     */
    validateRowsAndColumns() {
        const errors = [];

        // 행 검증
        for (let row = 0; row < this.n; row++) {
            const seen = new Set();
            for (let col = 0; col < this.n; col++) {
                const val = this.grid[row][col];
                if (val === 0) continue;
                if (val < 1 || val > this.n || seen.has(val)) {
                    errors.push({ row, col, type: 'duplicate' });
                }
                seen.add(val);
            }
        }

        // 열 검증
        for (let col = 0; col < this.n; col++) {
            const seen = new Set();
            for (let row = 0; row < this.n; row++) {
                const val = this.grid[row][col];
                if (val === 0) continue;
                if (val < 1 || val > this.n || seen.has(val)) {
                    errors.push({ row, col, type: 'duplicate' });
                }
                seen.add(val);
            }
        }

        return errors;
    }

    /**
     * 클루와 일치하는지 검증
     */
    validateClues() {
        const errors = [];

        // 그리드가 완성되지 않으면 클루 검증 불가
        for (let row = 0; row < this.n; row++) {
            for (let col = 0; col < this.n; col++) {
                if (this.grid[row][col] === 0) {
                    return { complete: false, errors: [] };
                }
            }
        }

        const calculateVisibility = (line) => {
            let visible = 0;
            let maxHeight = 0;
            for (const height of line) {
                if (height > maxHeight) {
                    visible++;
                    maxHeight = height;
                }
            }
            return visible;
        };

        // 상단 클루 검증
        for (let col = 0; col < this.n; col++) {
            const line = [];
            for (let row = 0; row < this.n; row++) {
                line.push(this.grid[row][col]);
            }
            const visible = calculateVisibility(line);
            if (visible !== this.clues.top[col]) {
                errors.push({ type: 'top', index: col, expected: this.clues.top[col], actual: visible });
            }
        }

        // 하단 클루 검증
        for (let col = 0; col < this.n; col++) {
            const line = [];
            for (let row = this.n - 1; row >= 0; row--) {
                line.push(this.grid[row][col]);
            }
            const visible = calculateVisibility(line);
            if (visible !== this.clues.bottom[col]) {
                errors.push({ type: 'bottom', index: col, expected: this.clues.bottom[col], actual: visible });
            }
        }

        // 왼쪽 클루 검증
        for (let row = 0; row < this.n; row++) {
            const visible = calculateVisibility(this.grid[row]);
            if (visible !== this.clues.left[row]) {
                errors.push({ type: 'left', index: row, expected: this.clues.left[row], actual: visible });
            }
        }

        // 오른쪽 클루 검증
        for (let row = 0; row < this.n; row++) {
            const line = [...this.grid[row]].reverse();
            const visible = calculateVisibility(line);
            if (visible !== this.clues.right[row]) {
                errors.push({ type: 'right', index: row, expected: this.clues.right[row], actual: visible });
            }
        }

        return { complete: true, errors };
    }

    /**
     * 전체 검증
     */
    validate() {
        const rowColErrors = this.validateRowsAndColumns();
        const clueValidation = this.validateClues();

        return {
            valid: rowColErrors.length === 0 && clueValidation.errors.length === 0,
            complete: clueValidation.complete,
            rowColErrors,
            clueErrors: clueValidation.errors
        };
    }
}
