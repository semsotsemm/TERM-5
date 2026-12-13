import http.server
import os
import socket
import sys


class QuizHandler(http.server.SimpleHTTPRequestHandler):
    """Serves static files from the script directory with UTF-8 and no-cache headers."""

    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=os.path.dirname(os.path.abspath(__file__)), **kwargs)

    def end_headers(self):
        self.send_header("Cache-Control", "no-cache, no-store, must-revalidate")
        super().end_headers()

    def guess_type(self, path):
        ctype = super().guess_type(path)
        if path.lower().endswith(".html"):
            return "text/html; charset=utf-8"
        return ctype


def get_lan_ip():
    """Returns the best-effort Wi-Fi/Ethernet LAN IPv4 address (preferring 192.168.x.x / 10.x.x.x)."""
    candidates = []
    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            ip = info[4][0]
            if not ip.startswith("127.") and not ip.startswith("172.18.") and not ip.startswith("26."):
                candidates.append(ip)
    except OSError:
        pass
    for prefix in ("192.168.1.", "192.168.0.", "192.168.", "10."):
        for ip in candidates:
            if ip.startswith(prefix):
                return ip
    if candidates:
        return candidates[0]
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))
            return s.getsockname()[0]
    except OSError:
        return "127.0.0.1"


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    server = http.server.ThreadingHTTPServer(("0.0.0.0", port), QuizHandler)
    lan_ip = get_lan_ip()
    print(f"Serving on http://0.0.0.0:{port}", flush=True)
    print(f"Local URL:  http://127.0.0.1:{port}", flush=True)
    print(f"Wi-Fi URL:  http://{lan_ip}:{port}", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer stopped.")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
