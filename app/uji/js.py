# Menjalankan JavaScript di halaman aplikasi lewat debugger WebView: python3 js.py "ekspresi"
import json, subprocess, sys, urllib.request
from websocket import create_connection
pid = subprocess.check_output(['adb', 'shell', 'pidof', 'id.smartbak.smartbak'], text=True).split()[0]
subprocess.check_call(['adb', 'forward', 'tcp:9222', 'localabstract:webview_devtools_remote_' + pid], stdout=subprocess.DEVNULL)
hal = [t for t in json.load(urllib.request.urlopen('http://127.0.0.1:9222/json', timeout=10)) if t.get('type') == 'page'][0]
ws = create_connection(hal['webSocketDebuggerUrl'], timeout=15, suppress_origin=True)
ws.send(json.dumps({'id': 1, 'method': 'Runtime.evaluate', 'params': {'expression': sys.argv[1], 'returnByValue': True}}))
while True:
    m = json.loads(ws.recv())
    if m.get('id') == 1: break
print(json.dumps(m['result']['result'].get('value'), ensure_ascii=False))
