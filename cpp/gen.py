#!/usr/bin/env python3
"""
Skyline/Skyscraper 퍼즐 테스트 케이스 생성기

라틴 방진을 생성하고 각 방향에서의 visibility를 계산하여
Skyline 퍼즐의 테스트 케이스를 자동으로 생성합니다.
"""

import random
from typing import List, Tuple


def create_latin_square(n: int) -> List[List[int]]:
    """
    N×N 라틴 방진을 생성합니다.
    
    Args:
        n: 방진의 크기
        
    Returns:
        N×N 라틴 방진 (2D 리스트)
    """
    # 백트래킹을 사용한 라틴 방진 생성
    grid = [[0] * n for _ in range(n)]
    
    def is_valid(row: int, col: int, num: int) -> bool:
        """현재 위치에 num을 배치할 수 있는지 확인"""
        # 같은 행에 num이 있는지 확인
        if num in grid[row]:
            return False
        # 같은 열에 num이 있는지 확인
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
        
        # 숫자를 랜덤 순서로 시도
        numbers = list(range(1, n + 1))
        random.shuffle(numbers)
        
        for num in numbers:
            if is_valid(row, col, num):
                grid[row][col] = num
                if solve(pos + 1):
                    return True
                grid[row][col] = 0
        
        return False
    
    solve(0)
    return grid


def calculate_visibility(line: List[int]) -> int:
    """
    한 방향에서 보이는 건물의 수를 계산합니다.
    
    Args:
        line: 건물 높이 리스트
        
    Returns:
        보이는 건물의 수
    """
    visible = 0
    max_height = 0
    
    for height in line:
        if height > max_height:
            visible += 1
            max_height = height
    
    return visible


def calculate_all_visibilities(grid: List[List[int]]) -> dict:
    """
    모든 방향에서의 visibility를 계산합니다.
    
    Args:
        grid: N×N 라틴 방진
        
    Returns:
        각 방향의 visibility 딕셔너리
    """
    n = len(grid)
    visibilities = {
        'top': [],      # 위에서 아래로 (각 열)
        'bottom': [],   # 아래에서 위로 (각 열)
        'left': [],     # 왼쪽에서 오른쪽으로 (각 행)
        'right': []     # 오른쪽에서 왼쪽으로 (각 행)
    }
    
    # 상단 (각 열을 위에서 아래로)
    for col in range(n):
        line = [grid[row][col] for row in range(n)]
        visibilities['top'].append(calculate_visibility(line))
    
    # 하단 (각 열을 아래에서 위로)
    for col in range(n):
        line = [grid[row][col] for row in range(n-1, -1, -1)]
        visibilities['bottom'].append(calculate_visibility(line))
    
    # 왼쪽 (각 행을 왼쪽에서 오른쪽으로)
    for row in range(n):
        line = grid[row]
        visibilities['left'].append(calculate_visibility(line))
    
    # 오른쪽 (각 행을 오른쪽에서 왼쪽으로)
    for row in range(n):
        line = grid[row][::-1]
        visibilities['right'].append(calculate_visibility(line))
    
    return visibilities


def print_puzzle(grid: List[List[int]], visibilities: dict):
    """
    Skyline 퍼즐을 보기 좋게 출력합니다.
    
    Args:
        grid: N×N 라틴 방진
        visibilities: 각 방향의 visibility
    """
    n = len(grid)
    
    print("\n" + "="*50)
    print(f"Skyline Puzzle (N={n})")
    print("="*50)
    
    # 상단 visibility
    print("\n    ", end="")
    for v in visibilities['top']:
        print(f"{v:3}", end="")
    print()
    
    print("   ┌" + "───"*n + "┐")
    
    # 그리드와 좌우 visibility
    for i in range(n):
        print(f"{visibilities['left'][i]:2} │", end="")
        for j in range(n):
            print(f"{grid[i][j]:3}", end="")
        print(f" │ {visibilities['right'][i]:2}")
    
    print("   └" + "───"*n + "┘")
    
    # 하단 visibility
    print("    ", end="")
    for v in visibilities['bottom']:
        print(f"{v:3}", end="")
    print("\n")
    
    # 한 줄 형태 출력 (상 → 하 → 좌 → 우 순서)
    print("[단일 라인 형식]")
    line_format = []
    
    # 상단 (왼쪽 → 오른쪽)
    line_format.extend(visibilities['top'])
    
    # 하단 (왼쪽 → 오른쪽)
    line_format.extend(visibilities['bottom'])
    
    # 좌측 (위 → 아래)
    line_format.extend(visibilities['left'])
    
    # 우측 (위 → 아래)
    line_format.extend(visibilities['right'])
    
    # 4개 그룹으로 나누어 출력 (각 방향별)
    groups = [
        line_format[0:n],           # 상단
        line_format[n:2*n],         # 하단
        line_format[2*n:3*n],       # 좌측
        line_format[3*n:4*n]        # 우측
    ]
    
    print("\"" + "  ".join([" ".join(map(str, group)) for group in groups]) + "\"")
    print()


def print_solution(grid: List[List[int]]):
    """
    정답 그리드를 출력합니다.
    
    Args:
        grid: N×N 라틴 방진
    """
    n = len(grid)
    print("\n[Solution]")
    print("┌" + "───"*n + "┐")
    for row in grid:
        print("│", end="")
        for val in row:
            print(f"{val:3}", end="")
        print(" │")
    print("└" + "───"*n + "┘")


def export_to_format(grid: List[List[int]], visibilities: dict, format_type: str = "text"):
    """
    퍼즐을 다양한 형식으로 내보냅니다.
    
    Args:
        grid: N×N 라틴 방진
        visibilities: 각 방향의 visibility
        format_type: 출력 형식 ("json" 또는 "text")
    """
    n = len(grid)
    
    # 단일 라인 형식 생성 (상 → 하 → 좌 → 우)
    line_format = []
    line_format.extend(visibilities['top'])
    line_format.extend(visibilities['bottom'])
    line_format.extend(visibilities['left'])
    line_format.extend(visibilities['right'])
    single_line = " ".join(map(str, line_format))
    
    if format_type == "json":
        import json
        data = {
            "size": n,
            "clues": {
                "top": visibilities['top'],
                "bottom": visibilities['bottom'],
                "left": visibilities['left'],
                "right": visibilities['right']
            },
            "clues_single_line": single_line,
            "solution": grid
        }
        return json.dumps(data, indent=2, ensure_ascii=False)
    
    elif format_type == "text":
        lines = []
        lines.append(f"Size: {n}")
        lines.append(f"Top: {' '.join(map(str, visibilities['top']))}")
        lines.append(f"Bottom: {' '.join(map(str, visibilities['bottom']))}")
        lines.append(f"Left: {' '.join(map(str, visibilities['left']))}")
        lines.append(f"Right: {' '.join(map(str, visibilities['right']))}")
        lines.append(f"Single Line: {single_line}")
        lines.append("Solution:")
        for row in grid:
            lines.append(' '.join(map(str, row)))
        return '\n'.join(lines)


def count_opposite_visibility_pairs(visibilities: dict) -> int:
    """마주보는 단서가 (1, 2) 또는 (2, 1)인 경우의 수를 센다."""

    def pair_count(a: List[int], b: List[int]) -> int:
        cnt = 0
        for x, y in zip(a, b):
            if {x, y} == {1, 2}:
                cnt += 1
        return cnt

    top_bottom = pair_count(visibilities['top'], visibilities['bottom'])
    left_right = pair_count(visibilities['left'], visibilities['right'])
    return top_bottom + left_right


def generate_multiple_puzzles(n: int, count: int = 3, require_pair12: bool = False):
    """
    여러 개의 퍼즐을 생성합니다.
    
    Args:
        n: 퍼즐 크기
        count: 생성할 퍼즐 개수
    """
    for i in range(count):
        print(f"\n{'='*60}")
        print(f"Puzzle #{i+1}")
        print('='*60)
        
        attempts = 0
        while True:
            attempts += 1
            grid = create_latin_square(n)
            visibilities = calculate_all_visibilities(grid)
            if not require_pair12:
                break
            if count_opposite_visibility_pairs(visibilities) >= 2:
                break
            if attempts >= 2000:
                print("경고: 조건을 만족하는 퍼즐을 찾지 못했습니다. 현재 결과를 출력합니다.")
                break
        
        print_puzzle(grid, visibilities)
        print_solution(grid)


if __name__ == "__main__":
    import sys
    
    # 커맨드 라인 인자 처리
    if len(sys.argv) > 1 and sys.argv[1] == '--json':
        n_arg = sys.argv[2] if len(sys.argv) > 2 else "4"
        try:
            n = int(n_arg)
        except ValueError:
            print(f"Invalid size: {n_arg}", file=sys.stderr)
            sys.exit(1)
        
        grid = create_latin_square(n)
        visibilities = calculate_all_visibilities(grid)
        print(export_to_format(grid, visibilities, format_type="json"))
        sys.exit(0)

    print("="*60)
    print("Skyline/Skyscraper 퍼즐 테스트 케이스 생성기")
    print("="*60)
    
    # 기본값: 4x4 퍼즐 3개 생성
    n = 4
    count = 3
    
    # 커맨드 라인 인자 처리
    if len(sys.argv) > 1:
        try:
            n = int(sys.argv[1])
            if n < 2 or n > 9:
                print("경고: N은 2~9 사이의 값을 권장합니다.")
        except ValueError:
            print(f"잘못된 크기 입력. 기본값 {n} 사용.")
    
    if len(sys.argv) > 2:
        try:
            count = int(sys.argv[2])
        except ValueError:
            print(f"잘못된 개수 입력. 기본값 {count} 사용.")
    
    require_pair12 = (n == 9)
    if len(sys.argv) > 3:
        mode = sys.argv[3].lower()
        if mode in {"any", "random"}:
            require_pair12 = False
        elif mode in {"easy", "pair12"}:
            require_pair12 = True

    # 퍼즐 생성
    generate_multiple_puzzles(n, count, require_pair12=require_pair12)