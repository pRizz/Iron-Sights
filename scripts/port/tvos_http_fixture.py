#!/usr/bin/env python3
"""A loopback HTTP server for test_tvos_http.sh (TV-003 Task 9).

Serves the answers port/src/port_tvos_http.m must tell apart, on 127.0.0.1
and a port the system picks, which it writes to the file named by its one
argument once it is listening. /echo and /denied are the request form's
(RA-TV): /echo says back the User-Agent and, to a POST, the Content-Type,
the body's length and the body; /denied is an error answer with a body.
Standard library only.
"""
import http.server
import sys
import time

OK_BODY = bytes(i % 251 for i in range(3000))
DENIED_BODY = b'{"Success":false,"Error":"Invalid"}'
# A 401 that asks for a login, as a server may: NSURLSession's own handling of the challenge
# must still hand the request form the status and the body.
CHALLENGE = (('WWW-Authenticate', 'Basic realm="fixture"'),)
BIG_SIZE = 2 << 20


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def answer(self, status, body=b'', headers=()):
        self.send_response(status)
        for name, value in headers:
            self.send_header(name, value)
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass   # the client stopped reading, as /big's test expects

    def agent_line(self):
        return f"agent={self.headers.get('User-Agent', '')}\n".encode('utf-8')

    def do_POST(self):
        body = self.rfile.read(int(self.headers.get('Content-Length', '0')))
        if self.path == '/echo':
            said = f"type={self.headers.get('Content-Type', '')}\nlength={len(body)}\n".encode('utf-8')
            self.answer(200, self.agent_line() + said + body)
        elif self.path == '/denied':
            self.answer(401, DENIED_BODY, CHALLENGE)
        else:
            self.answer(404)

    def do_GET(self):
        if self.path == '/ok':
            self.answer(200, OK_BODY)
        elif self.path == '/echo':
            self.answer(200, self.agent_line())
        elif self.path == '/denied':
            self.answer(401, DENIED_BODY, CHALLENGE)
        elif self.path == '/redirect':
            self.answer(302, headers=(('Location', '/ok'),))
        elif self.path == '/busy':
            self.answer(503, b'busy', (('Retry-After', '7'),))
        elif self.path == '/limited':
            self.answer(429, b'slow down')
        elif self.path == '/missing':
            self.answer(404, b'no')
        elif self.path == '/big':
            self.answer(200, bytes(BIG_SIZE))
        elif self.path == '/slow':
            self.send_response(200)
            self.send_header('Content-Length', str(1 << 20))
            self.end_headers()
            try:
                for _ in range(600):
                    self.wfile.write(bytes(1024))
                    self.wfile.flush()
                    time.sleep(0.1)
            except (BrokenPipeError, ConnectionResetError):
                pass
        else:
            self.answer(404)


def main() -> int:
    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    server.daemon_threads = True
    with open(sys.argv[1], 'w', encoding='ascii') as out:
        out.write(str(server.server_address[1]))
    server.serve_forever()
    return 0


if __name__ == '__main__':
    sys.exit(main())
