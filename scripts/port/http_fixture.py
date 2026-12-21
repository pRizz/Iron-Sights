"""A local HTTP server for the download tests (MAC-003, FORK-093): the macOS platform check's
download case asks it, never a real host, and so does the HTTPS transports' harness, which is on
the branch macos/strict until that branch lands.

  http_fixture.py PORTFILE [--log FILE]

Listens on 127.0.0.1 at a port the system picks and writes the port's number to PORTFILE once it
is listening (written whole: a reader never sees part of it). Each request's path is appended to
FILE, a line each, so a caller can show what was asked for, or that nothing was. It answers:

  /ok       200 with OK_BODY
  /moved    302 to /ok
  /missing  404
  /busy     503 with Retry-After: 7
  /big      200 with BIG_SIZE bytes
  /slow     200 with a body that never ends, a little at a time, until the client goes
  /echo     200 with what was asked, a line each: the method, the User-Agent, the Content-Type,
            then the request's body (GET or POST; FORK-136's request transport)
  /refused  POST only: 401 with REFUSED_BODY, an answer whose body matters though its status is an error
  anything else: 404

It runs until it is killed; SIGTERM and SIGINT stop it, and with it every /slow answer.
"""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import signal
import socketserver
import sys
import threading

OK_BODY = b'Iron Sights fixture body\n'
REFUSED_BODY = b'{"Success":false}'
BIG_SIZE = 2 << 20
SLOW_CHUNK = b'.' * 64
SLOW_INTERVAL_SECONDS = 0.05
ROUTES = {
    '/missing': (404, {}),
    '/busy': (503, {'Retry-After': '7'}),
    '/moved': (302, {'Location': '/ok'}),
}

stopping = threading.Event()
log_lock = threading.Lock()


class Handler(BaseHTTPRequestHandler):
    """Answers one request by its path (see the module's text)."""
    log_path: Path | None = None

    def do_GET(self) -> None:  # noqa: N802 (BaseHTTPRequestHandler's name)
        self.record()
        if self.path == '/ok':
            self.answer(200, {}, OK_BODY)
        elif self.path == '/big':
            self.answer(200, {}, bytes(range(256)) * (BIG_SIZE // 256))
        elif self.path == '/slow':
            self.slow()
        elif self.path == '/echo':
            self.echo(b'')
        else:
            status, headers = ROUTES.get(self.path, (404, {}))
            self.answer(status, headers, b'')

    def do_POST(self) -> None:  # noqa: N802 (BaseHTTPRequestHandler's name)
        self.record()
        body = self.rfile.read(int(self.headers.get('Content-Length') or 0))
        if self.path == '/echo':
            self.echo(body)
        elif self.path == '/refused':
            self.answer(401, {}, REFUSED_BODY)
        else:
            self.answer(404, {}, b'')

    def echo(self, body: bytes) -> None:
        lines = [self.command, self.headers.get('User-Agent', ''), self.headers.get('Content-Type', '')]
        self.answer(200, {}, '\n'.join(lines).encode('utf-8') + b'\n' + body)

    def answer(self, status: int, headers: dict[str, str], body: bytes) -> None:
        self.send_response(status)
        for name, value in headers.items():
            self.send_header(name, value)
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def slow(self) -> None:
        """No length and no end: the body lasts until the client hangs up or the server stops,
        so no thread is left writing after either."""
        self.send_response(200)
        self.send_header('Connection', 'close')
        self.end_headers()
        try:
            while not stopping.wait(SLOW_INTERVAL_SECONDS):
                self.wfile.write(SLOW_CHUNK)
                self.wfile.flush()
        except (BrokenPipeError, ConnectionResetError):
            pass
        self.close_connection = True

    def record(self) -> None:
        if self.log_path is None:
            return
        with log_lock, self.log_path.open('a', encoding='utf-8') as log:
            log.write(f'{self.path}\n')

    def log_message(self, format: str, *args) -> None:  # noqa: A002 (the base class's name)
        """Quiet: the request log, when asked for, is the record."""


class Server(ThreadingHTTPServer):
    """ThreadingHTTPServer without its name lookup of the address, which can wait for DNS."""
    daemon_threads = True

    def server_bind(self) -> None:
        socketserver.TCPServer.server_bind(self)
        self.server_name = '127.0.0.1'
        self.server_port = self.server_address[1]


def write_port(path: Path, port: int) -> None:
    """Writes PORT to PATH whole, through a temporary file renamed over it."""
    partial = path.with_name(path.name + '.partial')
    partial.write_text(f'{port}\n', encoding='ascii')
    os.replace(partial, path)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('portfile', type=Path)
    parser.add_argument('--log', type=Path, help='append each request\'s path to this file')
    args = parser.parse_args(argv)
    Handler.log_path = args.log
    if args.log is not None:
        args.log.touch()
    server = Server(('127.0.0.1', 0), Handler)

    def stop(_signum: int, _frame: object) -> None:
        stopping.set()
        threading.Thread(target=server.shutdown, daemon=True).start()

    signal.signal(signal.SIGTERM, stop)
    signal.signal(signal.SIGINT, stop)
    write_port(args.portfile, server.server_address[1])
    try:
        server.serve_forever(poll_interval=0.1)
    finally:
        server.server_close()
    return 0


if __name__ == '__main__':
    sys.exit(main())
