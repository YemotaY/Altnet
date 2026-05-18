#!/usr/bin/env python3
"""tools/dashboard/server.py — minimal websocket dashboard
Polls a gateway HTTP API and serves a tiny topology page."""
import argparse, json, time, urllib.request, http.server, threading

INDEX = b"""<!doctype html><html><body>
<h2>Altnet topology</h2>
<pre id=t>loading...</pre>
<script>
async function tick(){
  let r = await fetch('/topology'); document.getElementById('t').textContent = await r.text();
  setTimeout(tick, 2000);
} tick();
</script></body></html>"""

class H(http.server.BaseHTTPRequestHandler):
    gateway = ""
    def do_GET(self):
        if self.path == "/":
            self.send_response(200); self.send_header("Content-Type","text/html"); self.end_headers()
            self.wfile.write(INDEX); return
        if self.path == "/topology":
            try:
                with urllib.request.urlopen(self.gateway + "/api/topology", timeout=2) as r:
                    body = r.read()
            except Exception as e:
                body = json.dumps({"error": str(e)}).encode()
            self.send_response(200); self.send_header("Content-Type","application/json")
            self.end_headers(); self.wfile.write(body); return
        self.send_response(404); self.end_headers()
    def log_message(self, *a, **kw): pass

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--gateway", required=True, help="e.g. http://192.168.1.50")
    ap.add_argument("--port", type=int, default=8080)
    args = ap.parse_args()
    H.gateway = args.gateway
    print(f"http://localhost:{args.port}")
    http.server.HTTPServer(("0.0.0.0", args.port), H).serve_forever()
