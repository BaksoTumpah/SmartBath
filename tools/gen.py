# Membuat include/page.h, web/index.html, dan menyisipkan halaman ke worker/worker.js dari dashboard.html
import json, re
h = open('dashboard.html').read()
open('include/page.h', 'w').write('#pragma once\n#include <Arduino.h>\nconst char PAGE[] PROGMEM = R"HTML(' + h + ')HTML";\n')
online = h.replace('<head>', '<head><meta name="online" content="1">', 1)
open('web/index.html', 'w').write(online)
w = open('worker/worker.js').read()
w = re.sub(r"const PAGE = (`.*?</script>`|\".*?\");", lambda m: 'const PAGE = ' + json.dumps(online) + ';', w, count=1, flags=re.S)
if 'const H0' not in w:
    w = w.replace('export default { async fetch(req, env){', 'const H0 = { async fetch(req, env){', 1)
    w += """
const CORS = {'Access-Control-Allow-Origin':'*','Access-Control-Allow-Headers':'X-View,X-Key,Content-Type','Access-Control-Allow-Methods':'GET,POST,OPTIONS'};
export default { async fetch(req, env){
  if(req.method==='OPTIONS') return new Response(null,{status:204,headers:CORS});
  const r = await H0.fetch(req, env), h = new Headers(r.headers);
  for(const k in CORS) h.set(k, CORS[k]);
  return new Response(r.body,{status:r.status,headers:h});
}};
"""
open('worker/worker.js', 'w').write(w)
