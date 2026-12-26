#!/usr/bin/env python3
# Times the tiny web server. Needs the "Web server test" running in maddis-os.
import os, socket, statistics, subprocess, sys, threading, time
def get(port):
    t = time.perf_counter()
    with socket.create_connection(('127.0.0.1', port), timeout=5) as s:
        s.sendall(b'GET / HTTP/1.1\r\nHost: test\r\n\r\n'); data = b''
        while b'tiny program' not in data and (chunk := s.recv(4096)): data += chunk  # got it all, so hang up, like a browser
    if not data.startswith(b'HTTP/1.1 200') or b'hello from KolibriOS' not in data: raise OSError('bad page')
    return (time.perf_counter() - t) * 1000
def test(name, port, pages=300, people=8):
    try: get(port)
    except OSError as e: print(f'{name:<12} not answering ({e})'); return
    one = [get(port) for _ in range(pages)]
    ok, bad, lock, left = [], [0], threading.Lock(), iter(range(pages))
    def person():
        while True:
            with lock:
                if next(left, None) is None: return
            try: ok.append(get(port))
            except OSError: bad[0] += 1
    t = time.perf_counter(); crowd = [threading.Thread(target=person) for _ in range(people)]
    [c.start() for c in crowd]; [c.join() for c in crowd]; took = time.perf_counter() - t
    print(f'{name:<12} {statistics.median(one):7.2f} ms  {max(one):8.2f} ms  {1000 / statistics.mean(one):8.0f}  {len(ok) / took:14.0f}  {bad[0]:6}')
here = os.path.dirname(os.path.abspath(__file__))
linux = subprocess.Popen([os.path.join(here, 'hello-linux')]); time.sleep(.2)
print(f'{"":<12} {"one page":>10}  {"slowest":>11}  {"per sec":>8}  {"with 8 people":>14}  {"failed":>6}')
try: test('KolibriOS', int(sys.argv[1]) if len(sys.argv) > 1 else 8080); test('Linux', 8081)
finally: linux.terminate()
