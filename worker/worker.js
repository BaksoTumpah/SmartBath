// Secrets: KEY (kunci alat), VIEW (sandi pemantau), SA (JSON service account). Binding D1: DB
const PAGE = `<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Bak Online</title>
<style>body{font:18px system-ui;background:#d6d2a4;color:#3b1f36;max-width:420px;margin:auto;padding:16px;text-align:center}
#bak{height:220px;border:14px solid #97938a;border-top:0;background:#bdb9ae;position:relative;overflow:hidden}
#air{position:absolute;bottom:0;left:0;right:0;height:0;background:#3e7c86;border-top:6px solid #6aa3ab;transition:height 2s}
button{font:inherit;width:100%;padding:14px;margin-top:12px;background:#3b1f36;color:#d6d2a4;border:0}.sw{display:flex;border:2px solid #3b1f36;margin-bottom:12px}.sw>*{flex:1;padding:10px;color:#3b1f36;text-decoration:none}.sw>.on{background:#3b1f36;color:#d6d2a4}</style>
<h2>Smart Bathtub Online</h2><nav class="sw"><a id="lok">Lokal</a><span class="on">Online</span></nav><div id="login" hidden><input id="pw" type="password" placeholder="Sandi pemantau"><button onclick="localStorage.k=document.getElementById('pw').value;location.reload()">Masuk</button></div><div id="bak"><div id="air"></div></div><h1 id="p">-</h1><p id="s">Menyambung…</p><button id="b">Jeda alarm</button>
<script>
const H={'X-View':localStorage.k||''},$=i=>document.getElementById(i);
async function go(){try{const r=await fetch('/data',{headers:H});if(r.status==403){$('login').hidden=false;$('s').textContent='Masukkan sandi pemantau';return}
const x=await r.json(),v=x.v,h=Math.max(0,v.e-v.d),p=Math.min(100,h/(v.e-v.f)*100),old=Date.now()-x.at>30000;
if(v.ip)$('lok').href='http://'+v.ip;
$('air').style.height=p+'%';$('p').textContent=Math.round(p)+'% ('+h.toFixed(0)+' cm)';
$('s').textContent=old?'Alat offline/tidur. Terakhir: '+new Date(x.at).toLocaleString('id'):v.err?'Sensor bermasalah':v.full?(v.on?'AIR PENUH':'Penuh, dijeda'):'Siaga';
$('b').disabled=old||!(v.full&&v.on)}catch(e){$('s').textContent='Belum ada data'}setTimeout(go,5000)}
$('b').onclick=()=>fetch('/pause',{method:'POST',headers:H}).then(()=>$('s').textContent='Perintah dikirim, menunggu alat…');go();
</script>`;
const b64 = b => btoa(String.fromCharCode(...new Uint8Array(b))).replace(/\+/g,'-').replace(/\//g,'_').replace(/=+$/,'');
const enc = o => b64(new TextEncoder().encode(JSON.stringify(o)));
async function accessToken(sa){
  const t = Math.floor(Date.now()/1000);
  const data = enc({alg:'RS256',typ:'JWT'})+'.'+enc({iss:sa.client_email,scope:'https://www.googleapis.com/auth/firebase.messaging',aud:sa.token_uri,iat:t,exp:t+3600});
  const der = Uint8Array.from(atob(sa.private_key.replace(/-----[^-]+-----|\s/g,'')),c=>c.charCodeAt(0));
  const key = await crypto.subtle.importKey('pkcs8',der,{name:'RSASSA-PKCS1-v1_5',hash:'SHA-256'},false,['sign']);
  const sig = await crypto.subtle.sign('RSASSA-PKCS1-v1_5',key,new TextEncoder().encode(data));
  const r = await fetch(sa.token_uri,{method:'POST',body:new URLSearchParams({grant_type:'urn:ietf:params:oauth:grant-type:jwt-bearer',assertion:data+'.'+b64(sig)})});
  return (await r.json()).access_token;
}
export default { async fetch(req, env){
  const path = new URL(req.url).pathname, no = () => new Response('ditolak',{status:403});
  if(req.method==='GET' && path==='/') return new Response(PAGE,{headers:{'Content-Type':'text/html;charset=utf-8'}});
  await env.DB.prepare('CREATE TABLE IF NOT EXISTS s(id INTEGER PRIMARY KEY,v TEXT,at INTEGER,cmd INTEGER DEFAULT 0)').run();
  if(path==='/data' || path==='/pause'){
    if(!env.VIEW || req.headers.get('X-View')!==env.VIEW) return no();
    if(path==='/pause'){ await env.DB.prepare('UPDATE s SET cmd=? WHERE id=1').bind(Date.now()).run(); return new Response('ok'); }
    const r = await env.DB.prepare('SELECT v,at FROM s WHERE id=1').first();
    return r ? Response.json({v:JSON.parse(r.v),at:r.at}) : new Response('kosong',{status:404});
  }
  if(req.method!=='POST' || !env.KEY || req.headers.get('X-Key')!==env.KEY) return no();
  if(path==='/status'){
    const old = await env.DB.prepare('SELECT cmd FROM s WHERE id=1').first();
    await env.DB.prepare('INSERT OR REPLACE INTO s(id,v,at,cmd) VALUES(1,?,?,0)').bind(await req.text(),Date.now()).run();
    // perintah lebih lama dari 30 detik dianggap kedaluwarsa
    return new Response(old && Date.now()-old.cmd<30000 ? 'pause' : 'ok');
  }
  const full = (await req.text()).includes('full');
  const sa = JSON.parse(env.SA);
  const r = await fetch(`https://fcm.googleapis.com/v1/projects/${sa.project_id}/messages:send`,{
    method:'POST', headers:{Authorization:'Bearer '+await accessToken(sa),'Content-Type':'application/json'},
    body:JSON.stringify({message:{topic:'bak',
      notification:{title:full?'Bak sudah penuh':'Bak hampir penuh',body:full?'Segera matikan keran.':'Sebentar lagi penuh, cek keran.'},
      android:{priority:'HIGH',ttl:'300s',notification:{channel_id:'bak_alarm'}}}})});
  return new Response(await r.text(),{status:r.status});
}};
