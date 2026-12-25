# Membuat include/page.h, web/index.html, dan menyisipkan halaman ke worker/worker.js dari dashboard.html
import json, re
h = open('dashboard.html').read()
open('include/page.h', 'w').write('#pragma once\n#include <Arduino.h>\n#define FW_VERSION "' + open('app/version.txt').read().strip() + '"\nconst char PAGE[] PROGMEM = R"HTML(' + h + ')HTML";\n')
online = h.replace('<head>', '<head><meta name="online" content="1">', 1)
# alamat server bawaan untuk halaman online (isi tools/server.txt)
srv = open('tools/server.txt').read().strip()
# halaman untuk Worker memakai alamatnya sendiri; halaman web.app memakai alamat bawaan
online_web = online.replace("BASE=localStorage.w||''", "BASE=localStorage.w||'" + srv + "'", 1)
assert srv in online_web
pwa = ('<link rel="manifest" href="/manifest.webmanifest"><link rel="icon" href="/icon-192.png">'
       '<link rel="apple-touch-icon" href="/icon-192.png"><meta name="theme-color" content="#0e4f69">')
open('web/index.html', 'w').write(online_web.replace('<head>', '<head>' + pwa, 1))
w = open('worker/worker.js').read()
w = re.sub(r'^const PAGE = .*$', lambda m: 'const PAGE = ' + json.dumps(online) + ';', w, count=1, flags=re.M)
open('worker/worker.js', 'w').write(w)
