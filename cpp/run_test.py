#!/usr/bin/env python3
"""
Skyline/Skyscraper 퍼즐 테스트 자동화 스크립트

1. 내부 로직을 사용하여 퍼즐과 정답을 생성합니다.
2. C++로 작성된 sky_solver를 실행하여 퍼즐을 풉니다.
3. 생성된 정답과 솔버의 결과를 비교하여 테스트를 수행합니다.
"""

import random
import sys
import subprocess
import os
from typing import List, Dict

# --- 퍼즐 생성 로직 ---

def create_latin_square(n: int) -> List[List[int]]:
    """N×N 라틴 방진을 생성합니다."""
    grid = [[0] * n for _ in range(n)]
    
    def is_valid(row: int, col: int, num: int) -> bool:
        """현재 위치에 num을 배치할 수 있는지 확인"""
        if num in grid[row]:
            return False
        for r in range(n):
            if grid[r][col] == num:
                return False
        return True
    
    def solve(pos: int) -> bool:
        """백트래킹으로 라틴 방진 생성"""
        if pos == n * n:
            return True
        
        row = pos // n
        col = pos % n
        
        numbers = list(range(1, n + 1))
        random.shuffle(numbers)
        
        for num in numbers:
            if is_valid(row, col, num):
                grid[row][col] = num
                if solve(pos + 1):
                    return True
                grid[row][col] = 0
        
        return False
    
    if not solve(0):
        return [] # 생성 실패 시 빈 리스트 반환
    return grid


def calculate_visibility(line: List[int]) -> int:
    """한 방향에서 보이는 건물의 수를 계산합니다."""
    visible = 0
    max_height = 0
    for height in line:
        if height > max_height:
            visible += 1
            max_height = height
    return visible


def calculate_all_visibilities(grid: List[List[int]]) -> Dict[str, List[int]]:
    """모든 방향에서의 visibility를 계산합니다."""
    n = len(grid)
    visibilities = {
        'top': [], 'bottom': [], 'left': [], 'right': []
    }
    
    for col in range(n):
        visibilities['top'].append(calculate_visibility([grid[r][col] for r in range(n)]))
        visibilities['bottom'].append(calculate_visibility([grid[r][col] for r in range(n-1, -1, -1)]))
    
    for row in range(n):
        visibilities['left'].append(calculate_visibility(grid[row]))
        visibilities['right'].append(calculate_visibility(grid[row][::-1]))
    
    return visibilities

# --- 테스트 실행 로직 ---

def parse_grid_from_string(output: str, n: int) -> List[List[int]]:
    """솔버의 문자열 출력에서 마지막 N줄을 그리드로 변환합니다."""
    grid = []
    # 출력의 마지막 N개 줄만 선택
    lines = output.strip().split('\n')
    if len(lines) < n:
        return [] # 줄 수가 n보다 적으면 유효하지 않음
        
    grid_lines = lines[-n:]

    for line in grid_lines:
        try:
            row = [int(x) for x in line.strip().split()]
            if len(row) != n:
                # N x N 형태가 아닌 줄이 포함되어 있으면, 다른 줄을 시도
                return []
            grid.append(row)
        except (ValueError, TypeError):ㅊ
            return []  # 숫자로 변환할 수 없음
            
    if len(grid) != n:
        return []

    return grid

def is_latin_square(grid: List[List[int]]) -> bool:
    """주어진 그리드가 유효한 라틴 방진인지 확인합니다."""
    if not grid:
        return False
    n = len(grid)
    if n == 0:
        return True
    
    expected_set = set(range(1, n + 1))

    # 행 검사
    for r in range(n):
        if set(grid[r]) != expected_set:
            return False

    # 열 검사
    for c in range(n):
        col_set = {grid[r][c] for r in range(n)}
        if col_set != expected_set:
            return False
            
    return True

def verify_solution_with_clues(grid: List[List[int]], original_clues: Dict[str, List[int]]) -> bool:
    """솔버의 해답이 주어진 단서를 만족하는지 검증합니다."""
    if not grid:
        return False
    
    calculated_visibilities = calculate_all_visibilities(grid)
    
    return (calculated_visibilities['top'] == original_clues['top'] and
            calculated_visibilities['bottom'] == original_clues['bottom'] and
            calculated_visibilities['left'] == original_clues['left'] and
            calculated_visibilities['right'] == original_clues['right'])


def main():
    """메인 실행 함수"""
    script_dir = os.path.dirname(os.path.abspath(__file__))
    solver_path = os.path.join(script_dir, "sky_solver")

    if not os.path.exists(solver_path):
        print(f"오류: C++ 솔버 '{solver_path}'를 찾을 수 없습니다.", file=sys.stderr)
        print("먼저 'make'를 실행하여 솔버를 빌드하세요.", file=sys.stderr)
        sys.exit(1)

    size = int(sys.argv[1]) if len(sys.argv) > 1 else 4

    print(f"--- {size}x{size} 스카이스크래퍼 퍼즐 테스트 시작 ---")

    # 1. 퍼즐 생성
    solution_grid = create_latin_square(size)
    if not solution_grid:
        print("오류: 라틴 방진 생성에 실패했습니다.", file=sys.stderr)
        sys.exit(1)
        
    visibilities = calculate_all_visibilities(solution_grid)

    # C++ 솔버에 전달할 단서 문자열 생성 (상/하/좌/우 순서)
    clues_list = (
        visibilities['top'] + 
        visibilities['bottom'] + 
        visibilities['left'] + 
        visibilities['right']
    )
    clue_string = " ".join(map(str, clues_list))

    # 2. C++ 솔버 실행
    try:
        process = subprocess.run(
            [solver_path, clue_string],
            capture_output=True,
            text=True,
            check=True,
            timeout=30 # 타임아웃 설정 (30초)
        )
        solver_output = process.stdout.strip()
    except FileNotFoundError:
        print(f"오류: '{solver_path}'를 실행할 수 없습니다.", file=sys.stderr)
        sys.exit(1)
    except subprocess.CalledProcessError as e:
        print("❌ 테스트 실패: C++ 솔버가 오류를 반환했습니다.", file=sys.stderr)
        print(f"Return code: {e.returncode}", file=sys.stderr)
        print(f"Stderr: {e.stderr.strip()}", file=sys.stderr)
        sys.exit(1)
    except subprocess.TimeoutExpired:
        print("❌ 테스트 실패: C++ 솔버 실행 시간이 초과되었습니다.", file=sys.stderr)
        sys.exit(1)

    # 3. 결과 검증
    solver_grid = parse_grid_from_string(solver_output, size)
    
    is_valid_latin_square = is_latin_square(solver_grid)
    matches_clues = verify_solution_with_clues(solver_grid, visibilities)

    print_separator = lambda: print("-" * 40)

    if is_valid_latin_square and matches_clues:
        print("✅ 테스트 통과!")
        print_separator()
        print("입력 단서:")
        print(clue_string)
        print_separator()
        print("솔버가 찾은 유효한 정답 (시각화):")
        
        # 시각적 출력을 위해 솔버 다시 실행
        subprocess.run([solver_path, "--visual", clue_string])
        
    else:
        print("❌ 테스트 실패!")
        print_separator()
        print("입력 단서:")
        print(clue_string)
        print_separator()
        print("솔버 결과:")
        print(solver_output)
        print_separator()
        if not is_valid_latin_square:
            print("검증 실패: 솔버의 결과가 유효한 라틴 방진이 아닙니다.")
        if not matches_clues:
            print("검증 실패: 솔버의 결과가 주어진 단서를 만족하지 않습니다.")
        print_separator()
        sys.exit(1)

if __name__ == "__main__":
    main()
