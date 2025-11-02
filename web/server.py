#!/usr/bin/env python3
"""
스카이스크래퍼 퍼즐 웹 서버
C++ 솔버를 백엔드로 사용하는 HTTP 서버
"""

from http.server import HTTPServer, SimpleHTTPRequestHandler
import json
import subprocess
import os
import sys
from urllib.parse import parse_qs
import threading

class SkyscraperHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, solver_path=None, **kwargs):
        self.solver_path = solver_path
        super().__init__(*args, **kwargs)
    
    def do_POST(self):
        """POST 요청 처리 (퍼즐 풀기)"""
        if self.path == '/api/solve':
            self.handle_solve()
        else:
            self.send_error(404, "Not Found")
    
    def handle_solve(self):
        """퍼즐 풀기 API"""
        try:
            # 요청 본문 읽기
            content_length = int(self.headers['Content-Length'])
            post_data = self.rfile.read(content_length)
            data = json.loads(post_data.decode('utf-8'))
            
            # 클루 문자열 생성
            clues = data.get('clues', {})
            n = data.get('size', 0)
            
            if n < 4 or n > 20:
                self.send_json_response({'error': '잘못된 퍼즐 크기'}, 400)
                return
            
            # 클루 문자열 생성 (상 하 좌 우 순서)
            clue_parts = []
            clue_parts.extend([str(c) for c in clues.get('top', [])])
            clue_parts.extend([str(c) for c in clues.get('bottom', [])])
            clue_parts.extend([str(c) for c in clues.get('left', [])])
            clue_parts.extend([str(c) for c in clues.get('right', [])])
            
            clue_string = '  '.join([' '.join(clue_parts[i*n:(i+1)*n]) for i in range(4)])
            
            print(f"퍼즐 풀기: N={n}, 클루={clue_string}")
            
            # C++ 솔버 실행
            result = subprocess.run(
                [self.solver_path, clue_string],
                capture_output=True,
                text=True,
                timeout=30
            )
            
            if result.returncode != 0:
                self.send_json_response({
                    'error': '솔버 실행 실패',
                    'stderr': result.stderr
                }, 500)
                return
            
            # 출력 파싱
            output = result.stdout.strip()
            lines = output.split('\n')
            
            # 솔루션 그리드 찾기 (출력의 마지막 n줄)
            grid = []
            time_taken = 0.0
            
            # 거꾸로 순회하면서 마지막 n개의 유효한 숫자 행 찾기
            for line in reversed(lines):
                if len(grid) >= n:
                    break
                    
                # 시간 정보 추출
                if 'Time:' in line or '시간:' in line or 'ms' in line:
                    parts = line.split(':')
                    if len(parts) > 1:
                        try:
                            time_str = parts[1].strip().replace('ms', '').replace('초', '')
                            time_taken = float(time_str) / 1000.0 if 'ms' in line else float(time_str)
                        except:
                            pass
                    continue
                
                # 숫자 라인 파싱
                parts = line.strip().split()
                if len(parts) == n:
                    try:
                        row = [int(x) for x in parts]
                        # 모든 값이 1~n 범위인지 확인
                        if all(1 <= x <= n for x in row):
                            grid.insert(0, row)  # 앞에 삽입 (역순이므로)
                    except ValueError:
                        continue
            
            if len(grid) == n:
                self.send_json_response({
                    'solved': True,
                    'grid': grid,
                    'time': time_taken,
                    'output': output,
                    'logs': output  # 전체 로그 포함
                })
            else:
                self.send_json_response({
                    'solved': False,
                    'error': '솔루션을 찾을 수 없습니다',
                    'output': output,
                    'logs': output
                })
        
        except subprocess.TimeoutExpired:
            self.send_json_response({'error': '시간 초과 (30초)'}, 500)
        except Exception as e:
            print(f"오류: {e}")
            import traceback
            traceback.print_exc()
            self.send_json_response({'error': str(e)}, 500)
    
    def send_json_response(self, data, status=200):
        """JSON 응답 전송"""
        self.send_response(status)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Access-Control-Allow-Origin', '*')
        self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
        self.send_header('Access-Control-Allow-Headers', 'Content-Type')
        self.end_headers()
        self.wfile.write(json.dumps(data, ensure_ascii=False).encode('utf-8'))
    
    def do_OPTIONS(self):
        """CORS preflight 요청 처리"""
        self.send_response(200)
        self.send_header('Access-Control-Allow-Origin', '*')
        self.send_header('Access-Control-Allow-Methods', 'GET, POST, OPTIONS')
        self.send_header('Access-Control-Allow-Headers', 'Content-Type')
        self.end_headers()
    
    def end_headers(self):
        """CORS 헤더 추가"""
        self.send_header('Access-Control-Allow-Origin', '*')
        super().end_headers()


def find_solver():
    """C++ 솔버 실행 파일 찾기"""
    possible_paths = [
        '../cpp/sky_solver',
        '../cpp/build/sky_solver',
        './sky_solver',
        '../skyscraper_c/skyscraper',
        '../cpp_sky/build/solver'
    ]
    
    for path in possible_paths:
        full_path = os.path.abspath(path)
        if os.path.isfile(full_path) and os.access(full_path, os.X_OK):
            print(f"✓ 솔버를 찾았습니다: {full_path}")
            return full_path
    
    return None


def main():
    # 솔버 찾기
    solver_path = find_solver()
    
    if not solver_path:
        print("=" * 60)
        print("❌ C++ 솔버를 찾을 수 없습니다!")
        print("=" * 60)
        print("\n다음 중 하나를 실행하여 솔버를 빌드하세요:\n")
        print("  cd ../cpp && make")
        print("  cd ../skyscraper_c && make")
        print("  cd ../cpp_sky && make")
        print("\n또는 솔버 경로를 인자로 지정하세요:")
        print("  python3 server.py /path/to/solver")
        print("=" * 60)
        sys.exit(1)
    
    # 솔버 테스트
    print("\n솔버 테스트 중...")
    try:
        result = subprocess.run(
            [solver_path, "2 2 1 2 1 2 2 2"],
            capture_output=True,
            text=True,
            timeout=5
        )
        if result.returncode == 0:
            print("✓ 솔버가 정상적으로 작동합니다\n")
        else:
            print("⚠ 솔버가 실행되었지만 오류가 발생했습니다")
            print(f"stderr: {result.stderr}\n")
    except Exception as e:
        print(f"⚠ 솔버 테스트 실패: {e}\n")
    
    # 서버 시작
    port = 8080
    
    def handler(*args, **kwargs):
        SkyscraperHandler(*args, solver_path=solver_path, **kwargs)
    
    server = HTTPServer(('', port), handler)
    
    print("=" * 60)
    print("🚀 스카이스크래퍼 퍼즐 서버 시작!")
    print("=" * 60)
    print(f"\n📍 주소: http://localhost:{port}")
    print(f"🔧 솔버: {solver_path}")
    print(f"\n사용 가능한 API:")
    print(f"  POST /api/solve - 퍼즐 풀기")
    print(f"\n서버를 중지하려면 Ctrl+C를 누르세요\n")
    print("=" * 60)
    
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n\n서버를 종료합니다...")
        server.shutdown()


if __name__ == '__main__':
    if len(sys.argv) > 1:
        # 솔버 경로가 인자로 제공된 경우
        solver_path = sys.argv[1]
        if not os.path.isfile(solver_path):
            print(f"오류: 솔버를 찾을 수 없습니다: {solver_path}")
            sys.exit(1)
    
    main()
