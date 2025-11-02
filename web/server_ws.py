#!/usr/bin/env python3
"""
스카이스크래퍼 퍼즐 웹 서버 (WebSocket 지원)
C++ 솔버를 백엔드로 사용하는 HTTP + WebSocket 서버
"""

from http.server import HTTPServer, SimpleHTTPRequestHandler
import json
import subprocess
import os
import sys
import threading
import asyncio
import websockets
from urllib.parse import parse_qs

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
        """퍼즐 풀기 API (HTTP 폴백용)"""
        try:
            content_length = int(self.headers['Content-Length'])
            post_data = self.rfile.read(content_length)
            data = json.loads(post_data.decode('utf-8'))
            
            clues = data.get('clues', {})
            n = data.get('size', 0)
            
            if n < 4 or n > 20:
                self.send_json_response({'error': '잘못된 퍼즐 크기'}, 400)
                return
            
            clue_parts = []
            clue_parts.extend([str(c) for c in clues.get('top', [])])
            clue_parts.extend([str(c) for c in clues.get('bottom', [])])
            clue_parts.extend([str(c) for c in clues.get('left', [])])
            clue_parts.extend([str(c) for c in clues.get('right', [])])
            
            clue_string = '  '.join([' '.join(clue_parts[i*n:(i+1)*n]) for i in range(4)])
            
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
            
            output = result.stdout.strip()
            lines = output.split('\n')
            
            grid = []
            for line in reversed(lines):
                if len(grid) >= n:
                    break
                parts = line.strip().split()
                if len(parts) == n:
                    try:
                        row = [int(x) for x in parts]
                        if all(1 <= x <= n for x in row):
                            grid.insert(0, row)
                    except ValueError:
                        continue
            
            if len(grid) == n:
                self.send_json_response({
                    'solved': True,
                    'grid': grid,
                    'logs': output
                })
            else:
                self.send_json_response({
                    'solved': False,
                    'error': '솔루션을 찾을 수 없습니다',
                    'logs': output
                })
        
        except Exception as e:
            print(f"오류: {e}")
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


# WebSocket 서버
connected_clients = set()
solver_path_global = None

async def solve_puzzle_streaming(websocket, data):
    """퍼즐을 풀고 실시간으로 출력 스트리밍 (상세 로깅)"""
    try:
        clues = data.get('clues', {})
        n = data.get('size', 0)
        
        if n < 4 or n > 20:
            await websocket.send(json.dumps({
                'type': 'error',
                'message': '잘못된 퍼즐 크기'
            }))
            return
        
        clue_parts = []
        clue_parts.extend([str(c) for c in clues.get('top', [])])
        clue_parts.extend([str(c) for c in clues.get('bottom', [])])
        clue_parts.extend([str(c) for c in clues.get('left', [])])
        clue_parts.extend([str(c) for c in clues.get('right', [])])
        
        clue_string = '  '.join([' '.join(clue_parts[i*n:(i+1)*n]) for i in range(4)])
        
        print(f"[WebSocket] 퍼즐 풀기: N={n}")
        
        # 시작 메시지
        await websocket.send(json.dumps({
            'type': 'start',
            'message': '퍼즐 풀이 시작...'
        }))
        
        # C++ 솔버 실행 (실시간 출력)
        process = subprocess.Popen(
            [solver_path_global, clue_string],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            bufsize=1
        )
        
        all_output = []
        current_grid = [[0] * n for _ in range(n)]
        step_count = 0
        backtrack_count = 0
        
        # 실시간으로 출력 읽기 및 파싱
        while True:
            line = process.stdout.readline()
            if not line:
                break
            
            line_stripped = line.rstrip()
            all_output.append(line_stripped)
            
            # 로그 타입별 파싱
            import re
            
            # [DEPTH] - 백트래킹 깊이
            if '[DEPTH]' in line:
                match = re.search(r'level=(\d+).*?cell=\((\d+),\s*(\d+)\).*?domain_size=(\d+).*?options=\[([\d,]+)\]', line)
                if match:
                    depth = int(match.group(1))
                    row = int(match.group(2)) - 1
                    col = int(match.group(3)) - 1
                    domain_size = int(match.group(4))
                    options = [int(x) for x in match.group(5).split(',')]
                    
                    await websocket.send(json.dumps({
                        'type': 'depth',
                        'depth': depth,
                        'row': row,
                        'col': col,
                        'domain_size': domain_size,
                        'options': options,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.05)
            
            # [TRY] - 값 시도
            elif '[TRY]' in line:
                match = re.search(r'depth=(\d+).*?cell=\((\d+),\s*(\d+)\).*?value=(\d+).*?attempt=(\d+)/(\d+)', line)
                if match:
                    depth = int(match.group(1))
                    row = int(match.group(2)) - 1
                    col = int(match.group(3)) - 1
                    value = int(match.group(4))
                    attempt = int(match.group(5))
                    total = int(match.group(6))
                    
                    await websocket.send(json.dumps({
                        'type': 'try',
                        'depth': depth,
                        'row': row,
                        'col': col,
                        'value': value,
                        'attempt': attempt,
                        'total': total,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.03)
            
            # [SET] - 값 설정
            elif '[SET]' in line:
                match = re.search(r'\((\d+),\s*(\d+)\).*?=\s*(\d+)', line)
                if match:
                    row = int(match.group(1)) - 1
                    col = int(match.group(2)) - 1
                    value = int(match.group(3))
                    
                    if 0 <= row < n and 0 <= col < n:
                        current_grid[row][col] = value
                        step_count += 1
                        
                        await websocket.send(json.dumps({
                            'type': 'set',
                            'row': row,
                            'col': col,
                            'value': value,
                            'grid': current_grid,
                            'step': step_count,
                            'message': line_stripped
                        }))
                        await asyncio.sleep(0.02)
            
            # [FORCED] - 강제 할당 (도메인 크기 1)
            elif '[FORCED]' in line:
                match = re.search(r'\((\d+),\s*(\d+)\).*?must be\s*(\d+)', line)
                if match:
                    row = int(match.group(1)) - 1
                    col = int(match.group(2)) - 1
                    value = int(match.group(3))
                    
                    if 0 <= row < n and 0 <= col < n:
                        current_grid[row][col] = value
                        
                        await websocket.send(json.dumps({
                            'type': 'forced',
                            'row': row,
                            'col': col,
                            'value': value,
                            'grid': current_grid,
                            'message': line_stripped
                        }))
                        await asyncio.sleep(0.03)
            
            # [DOMAIN_REDUCE] - 도메인 축소
            elif '[DOMAIN_REDUCE]' in line:
                match = re.search(r'\((\d+),\s*(\d+)\).*?removed=\[([\d,]+)\].*?keeping=(\d+)', line)
                if match:
                    row = int(match.group(1)) - 1
                    col = int(match.group(2)) - 1
                    removed = [int(x) for x in match.group(3).split(',')]
                    keeping = int(match.group(4))
                    
                    await websocket.send(json.dumps({
                        'type': 'domain_reduce',
                        'row': row,
                        'col': col,
                        'removed': removed,
                        'keeping': keeping,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.01)
            
            # [REMOVE] - 도메인에서 값 제거
            elif '[REMOVE]' in line:
                match = re.search(r'\((\d+),\s*(\d+)\).*?removed value\s*(\d+).*?domain size:\s*(\d+)', line)
                if match:
                    row = int(match.group(1)) - 1
                    col = int(match.group(2)) - 1
                    value = int(match.group(3))
                    domain_size = int(match.group(4))
                    
                    await websocket.send(json.dumps({
                        'type': 'remove_value',
                        'row': row,
                        'col': col,
                        'value': value,
                        'domain_size': domain_size,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.01)
            
            # [BACKTRACK] - 백트래킹
            elif '[BACKTRACK]' in line:
                match = re.search(r'depth=(\d+).*?cell=\((\d+),\s*(\d+)\).*?value=(\d+)', line)
                if match:
                    depth = int(match.group(1))
                    row = int(match.group(2)) - 1
                    col = int(match.group(3)) - 1
                    value = int(match.group(4))
                    backtrack_count += 1
                    
                    await websocket.send(json.dumps({
                        'type': 'backtrack',
                        'depth': depth,
                        'row': row,
                        'col': col,
                        'value': value,
                        'count': backtrack_count,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.02)
            
            # [SUCCESS] - 성공
            elif '[SUCCESS]' in line:
                match = re.search(r'depth=(\d+).*?cell=\((\d+),\s*(\d+)\).*?value=(\d+)', line)
                if match:
                    depth = int(match.group(1))
                    row = int(match.group(2)) - 1
                    col = int(match.group(3)) - 1
                    value = int(match.group(4))
                    
                    await websocket.send(json.dumps({
                        'type': 'success',
                        'depth': depth,
                        'row': row,
                        'col': col,
                        'value': value,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.03)
            
            # [PRUNED] - 가지치기
            elif '[PRUNED]' in line:
                match = re.search(r'depth=(\d+).*?cell\s*\((\d+),\s*(\d+)\)', line)
                if match:
                    depth = int(match.group(1))
                    row = int(match.group(2)) - 1
                    col = int(match.group(3)) - 1
                    
                    await websocket.send(json.dumps({
                        'type': 'pruned',
                        'depth': depth,
                        'row': row,
                        'col': col,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.02)
            
            # [DEADEND] - 막다른 길
            elif '[DEADEND]' in line:
                match = re.search(r'depth=(\d+).*?cell=\((\d+),\s*(\d+)\)', line)
                if match:
                    depth = int(match.group(1))
                    row = int(match.group(2)) - 1
                    col = int(match.group(3)) - 1
                    
                    await websocket.send(json.dumps({
                        'type': 'deadend',
                        'depth': depth,
                        'row': row,
                        'col': col,
                        'message': line_stripped
                    }))
                    await asyncio.sleep(0.02)
            
            # [CONFLICT] - 제약 조건 충돌
            elif '[CONFLICT]' in line:
                await websocket.send(json.dumps({
                    'type': 'conflict',
                    'message': line_stripped
                }))
                await asyncio.sleep(0.02)
            
            # [deduce] - 추론
            elif '[deduce]' in line:
                match = re.search(r'\((\d+),\s*(\d+)\).*?(\d+)', line)
                if match:
                    row = int(match.group(1)) - 1
                    col = int(match.group(2)) - 1
                    value = int(match.group(3))
                    
                    if 0 <= row < n and 0 <= col < n:
                        current_grid[row][col] = value
                        
                        await websocket.send(json.dumps({
                            'type': 'deduce',
                            'row': row,
                            'col': col,
                            'value': value,
                            'grid': current_grid,
                            'message': line_stripped
                        }))
                        await asyncio.sleep(0.02)
        
        process.wait()
        
        # 솔루션 추출
        grid = []
        for line in reversed(all_output):
            if len(grid) >= n:
                break
            parts = line.strip().split()
            if len(parts) == n:
                try:
                    row = [int(x) for x in parts]
                    if all(1 <= x <= n for x in row):
                        grid.insert(0, row)
                except ValueError:
                    continue
        
        if len(grid) == n and process.returncode == 0:
            await websocket.send(json.dumps({
                'type': 'complete',
                'solved': True,
                'grid': grid,
                'steps': step_count,
                'backtracks': backtrack_count,
                'message': f'퍼즐 해결 완료! ({step_count} 단계, {backtrack_count} 백트랙)'
            }))
        else:
            stderr = process.stderr.read()
            await websocket.send(json.dumps({
                'type': 'complete',
                'solved': False,
                'error': stderr or '솔루션을 찾을 수 없습니다'
            }))
    
    except Exception as e:
        print(f"[WebSocket] 오류: {e}")
        await websocket.send(json.dumps({
            'type': 'error',
            'message': str(e)
        }))

async def websocket_handler(websocket):
    """WebSocket 연결 핸들러"""
    connected_clients.add(websocket)
    print(f"[WebSocket] 클라이언트 연결됨. 총 {len(connected_clients)}개")
    
    try:
        async for message in websocket:
            try:
                data = json.loads(message)
                action = data.get('action')
                
                if action == 'solve':
                    await solve_puzzle_streaming(websocket, data)
                else:
                    await websocket.send(json.dumps({
                        'type': 'error',
                        'message': f'알 수 없는 액션: {action}'
                    }))
            
            except json.JSONDecodeError:
                await websocket.send(json.dumps({
                    'type': 'error',
                    'message': '잘못된 JSON 형식'
                }))
    
    except websockets.exceptions.ConnectionClosed:
        pass
    
    finally:
        connected_clients.remove(websocket)
        print(f"[WebSocket] 클라이언트 연결 해제. 총 {len(connected_clients)}개")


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


def run_http_server(port, solver_path, host='0.0.0.0'):
    """HTTP 서버 실행"""
    def handler(*args, **kwargs):
        SkyscraperHandler(*args, solver_path=solver_path, **kwargs)
    
    server = HTTPServer((host, port), handler)
    print(f"📡 HTTP 서버: http://{host}:{port}")
    server.serve_forever()


def run_websocket_server(port, host='0.0.0.0'):
    """WebSocket 서버 실행"""
    async def start_ws_server():
        async with websockets.serve(websocket_handler, host, port):
            print(f"🔌 WebSocket 서버: ws://{host}:{port}")
            await asyncio.Future()  # 계속 실행
    
    asyncio.run(start_ws_server())


def main():
    global solver_path_global
    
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
        print("  python3 server_ws.py /path/to/solver")
        print("=" * 60)
        sys.exit(1)
    
    solver_path_global = solver_path
    
    # 솔버 테스트
    print("\n솔버 테스트 중...")
    try:
        result = subprocess.run(
            [solver_path, "2 2 1 2  1 2 2 2  2 1 2 2  2 2 2 1"],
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
    
    http_port = 8080
    ws_port = 8081
    host = '0.0.0.0'  # 모든 인터페이스에서 접속 가능
    
    # IP 주소 가져오기
    import socket
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        local_ip = s.getsockname()[0]
        s.close()
    except:
        local_ip = 'localhost'
    
    print("=" * 60)
    print("🚀 스카이스크래퍼 퍼즐 서버 시작!")
    print("=" * 60)
    print(f"\n📍 접속 주소:")
    print(f"  로컬: http://localhost:{http_port}")
    print(f"  네트워크: http://{local_ip}:{http_port}")
    print(f"\n🔧 솔버: {solver_path}")
    print(f"\n사용 가능한 서비스:")
    print(f"  HTTP 서버: http://{host}:{http_port}")
    print(f"  WebSocket: ws://{host}:{ws_port}")
    print(f"\n💡 다른 기기에서 접속하려면:")
    print(f"   같은 Wi-Fi에 연결 후 http://{local_ip}:{http_port} 접속")
    print(f"\n서버를 중지하려면 Ctrl+C를 누르세요\n")
    print("=" * 60)
    
    # HTTP 서버를 별도 스레드에서 실행
    http_thread = threading.Thread(
        target=run_http_server,
        args=(http_port, solver_path, host),
        daemon=True
    )
    http_thread.start()
    
    # WebSocket 서버를 메인 스레드에서 실행
    try:
        run_websocket_server(ws_port, host)
    except KeyboardInterrupt:
        print("\n\n서버를 종료합니다...")


if __name__ == '__main__':
    if len(sys.argv) > 1:
        solver_path_global = sys.argv[1]
        if not os.path.isfile(solver_path_global):
            print(f"오류: 솔버를 찾을 수 없습니다: {solver_path_global}")
            sys.exit(1)
    
    # websockets 모듈 확인
    try:
        import websockets
    except ImportError:
        print("=" * 60)
        print("❌ websockets 모듈이 설치되지 않았습니다!")
        print("=" * 60)
        print("\n다음 명령어로 설치하세요:\n")
        print("  pip3 install websockets")
        print("\n또는:")
        print("  python3 -m pip install websockets")
        print("=" * 60)
        sys.exit(1)
    
    main()
