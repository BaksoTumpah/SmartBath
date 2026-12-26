# Alat tiruan untuk uji aplikasi di emulator: python3 alat.py PORT
import json, sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
CFG = dict(empty=180, full=137, reset=142, rise=2, group='', sch=0, s1='22:00', s2='05:00', tz=8, man=60, chk=3, dlt=2,
           hold=5, near=142, url='http://10.0.2.2:8081', apk='http://10.0.2.2:8081/a.apk', bz=0, sip='', ring=77, snz=2, nsec=10, emg=1, tnd=5, tng=20, ovr=47, bak=55)
ST = dict(bs=0, off=0, lb=0, ao=0, ml=0, fw='17.0', us=0, up=0, mr=0, sr=0, bp=0, rs=-60, em=0, sz=0, isi=0,
          d=150.0, t=40.0, h=30.0, p=69.8, full=0, on=1, err=0, sw=0, zz=0, cfg=CFG)
class H(BaseHTTPRequestHandler):
    def do_GET(self):
        print('REQ', self.path, self.headers.get('Upgrade') or '', flush=True)
        body = json.dumps(ST if self.path == '/api/status' else []).encode() if self.path.startswith('/api/') else b'<h1>DARI ALAT</h1>'
        self.send_response(200); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
    def log_message(self, *a): pass
ThreadingHTTPServer(('0.0.0.0', int(sys.argv[1])), H).serve_forever()
