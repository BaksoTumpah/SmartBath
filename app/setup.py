# Menyiapkan berkas yang dibuat saat build: halaman, ikon, suara, dan setelan Firebase
import json, shutil, pathlib
from PIL import Image
main = pathlib.Path('app/android/app/src/main')
res, assets = main/'res', main/'assets'
g = json.load(open('app/google-services.json'))
c = g['client'][0]
vals = {'google_app_id': c['client_info']['mobilesdk_app_id'], 'google_api_key': c['api_key'][0]['current_key'],
        'gcm_defaultSenderId': g['project_info']['project_number'], 'project_id': g['project_info']['project_id']}
(res/'values/firebase.xml').write_text('<resources>' + ''.join(f'<string name="{k}" translatable="false">{v}</string>' for k, v in vals.items()) + '</resources>')
(res/'raw').mkdir(exist_ok=True); shutil.copy('app/alarm.wav', res/'raw/alarm.wav')
(res/'raw/keep.xml').write_text('<resources xmlns:tools="http://schemas.android.com/tools" tools:keep="@raw/alarm,@string/google_*,@string/gcm_defaultSenderId,@string/project_id"/>')
for d, px in {'mdpi':48,'hdpi':72,'xhdpi':96,'xxhdpi':144,'xxxhdpi':192}.items():
    (res/f'mipmap-{d}').mkdir(exist_ok=True)
    Image.open('app/icon.png').convert('RGBA').resize((px, px)).save(res/f'mipmap-{d}/ic_launcher.png')
# halaman yang sama dengan alat (dashboard.html); versi online ditandai meta seperti di tools/gen.py
assets.mkdir(exist_ok=True)
h = open('dashboard.html').read()
shutil.copy('app/app.js', assets/'app.js')
(assets/'lokal.html').write_text(h)
srv = open('tools/server.txt').read().strip()
online = h.replace('<head>', '<head><meta name="online" content="1">', 1)
lama = "BASE=localStorage.w||''"
assert lama in online
(assets/'online.html').write_text(online.replace(lama, "BASE=localStorage.w||(location.hostname.endsWith('web.app')?'" + srv + "':'')", 1))
