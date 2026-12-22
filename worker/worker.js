// SmartBath server (Cloudflare Worker + Durable Object).
// Secret: KEY (alat), VIEW (sandi pemantau), SA (JSON service account Firebase). Binding: HUB.
import { DurableObject } from "cloudflare:workers";
const PAGE = "<!doctype html><html lang=\"id\"><head><meta name=\"online\" content=\"1\"><meta charset=\"utf-8\">\n<meta name=\"viewport\" content=\"width=device-width,initial-scale=1,viewport-fit=cover\">\n<title>SmartBath</title>\n<meta name=\"claude:search\" content=\"Dasbor pemantau tinggi air bak mandi dengan animasi bak, keran, gelombang, dan bebek karet. Ada tombol jeda alarm serta mode simulasi jika perangkat tidak tersambung.\">\n<style>\n:root{--bg:#d6d2a4;--ink:#3b1f36;--panel:#e8e5c4;--water:#3e7c86;--hot:#b3245c;--wall:#97938a;--in:#bdb9ae}\n@media(prefers-color-scheme:dark){:root{color-scheme:dark;--bg:#2b1a29;--ink:#e6e2b8;--panel:#3a2537;--wall:#77736c;--in:#54514c}}\nbody{margin:0;padding:env(safe-area-inset-top) 0 env(safe-area-inset-bottom);font:16px \"Trebuchet MS\",system-ui,sans-serif;background:var(--bg);color:var(--ink)}\nmain{max-width:520px;margin:auto;padding:18px}h1{font:700 1.5rem Georgia,serif;margin:0}\n.row{display:flex;justify-content:space-between;align-items:end;gap:10px}\nsvg{width:100%;display:block;margin:8px 0}#pct{font:700 4.2rem/1 Georgia,serif}\n.box{border-top:3px solid var(--ink);padding:12px 0;margin-top:8px}\nbutton{font:inherit;font-weight:700;width:100%;padding:15px;margin-top:12px;border:2px solid var(--ink);border-radius:4px;background:var(--ink);color:var(--bg)}\nbutton.alt{background:var(--panel);color:var(--ink)}\ninput{width:100%;box-sizing:border-box;padding:9px;margin:4px 0 10px;font:inherit;background:var(--panel);color:var(--ink);border:1px solid var(--ink);border-radius:2px}\n.full{--water:#8a3f78}.full #state,.full #pct{color:var(--hot)}\n.w{animation:w 4s linear infinite}.w2{animation:w 6s linear infinite reverse;opacity:.45}@keyframes w{to{transform:translateX(-80px)}}\n#stream{stroke-dasharray:14 4;animation:s .35s linear infinite}@keyframes s{to{stroke-dashoffset:-18}}\n.g{animation:g 3s ease-in-out infinite alternate}@keyframes g{from{transform:rotate(-7deg)}to{transform:rotate(7deg)}}\n@media(prefers-reduced-motion:reduce){*{animation:none!important}}\nbutton:disabled{opacity:.5}\n#gear{width:48px;height:48px;padding:9px;margin:0;flex:none}#gear svg{margin:0}\nfieldset{border:2px solid var(--ink);border-radius:4px;margin:0 0 14px;padding:10px 12px}legend{font:700 1.05rem Georgia,serif;padding:0 6px}select{width:100%;padding:9px;font:inherit}\n.sw{display:flex;border:2px solid var(--ink);border-radius:4px;margin:10px 0}.sw>*{flex:1;text-align:center;padding:10px;color:var(--ink);text-decoration:none;font-weight:700}.sw>.on{background:var(--ink);color:var(--bg)}\n.dl{display:block;text-align:center;padding:12px;margin:10px 0;border:2px dashed var(--ink);color:var(--ink);font-weight:700;text-decoration:none}\n[hidden]{display:none!important}\n#temp{margin:10px 0 0;font-weight:700;font-size:1.05rem}#tw{margin:4px 0 0;color:var(--hot);font-weight:700}\n.ev{padding:8px 0;border-bottom:1px solid var(--ink)}.ev b{display:block}\n#bell,#gear{width:48px;height:48px;padding:9px;margin:0;flex:none}\n</style></head><body><main>\n<div class=\"row\"><div><h1>SmartBath</h1><small id=\"conn\">Menyambung\u2026</small></div><div style=\"display:flex;gap:8px\"><button id=\"bell\" aria-label=\"Notifikasi\"><svg viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\" stroke-linejoin=\"round\"><path d=\"M12 3a6 6 0 0 0-6 6v4l-2 3h16l-2-3V9a6 6 0 0 0-6-6zM10 19a2 2 0 0 0 4 0\"/></svg></button><button id=\"gear\" aria-label=\"Pengaturan\"><svg viewBox=\"0 0 24 24\"><circle cx=\"12\" cy=\"12\" r=\"8\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"4\" stroke-dasharray=\"3.3 2.98\"/><circle cx=\"12\" cy=\"12\" r=\"5\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"3\"/></svg></button></div></div><div id=\"home\"><div id=\"login\" hidden><input id=\"srv\" placeholder=\"Alamat server (https://\u2026.workers.dev)\" hidden><input id=\"pw\" type=\"password\" placeholder=\"Sandi pemantau\"><button id=\"go\">Masuk</button></div><a class=\"dl\" id=\"dl\" href=\"https://github.com/BaksoTumpah/SmartBath/releases/latest/download/SmartBath.apk\">Unduh aplikasi SmartBath<br><small>butuh internet; tanpa internet, buka halaman ini lewat Chrome</small></a><nav class=\"sw\"><span class=\"on\">Lokal</span><a href=\"#\" id=\"on\">Online</a></nav>\n<svg viewBox=\"0 0 400 290\" role=\"img\" aria-label=\"Bak mandi semen dan tinggi airnya\">\n<defs><filter id=\"n\" x=\"0\" y=\"0\" width=\"100%\" height=\"100%\"><feTurbulence baseFrequency=\".8\" numOctaves=\"2\"/><feColorMatrix values=\"0 0 0 0 .2 0 0 0 0 .18 0 0 0 0 .16 0 0 0 .5 0\"/><feComposite in2=\"SourceGraphic\" operator=\"in\"/></filter><clipPath id=\"c\"><path d=\"M70 82H330V250H70Z\"/></clipPath></defs>\n<path d=\"M44 82L70 56H382L356 82Z\" fill=\"var(--wall)\"/><path d=\"M356 82L382 56V244L356 270Z\" fill=\"#6f6b64\"/>\n<path d=\"M70 82L88 64H356L330 82Z\" fill=\"var(--in)\"/>\n<path d=\"M44 82H356V270H44Z\" fill=\"var(--wall)\"/><path d=\"M44 82H356V270H44Z\" filter=\"url(#n)\"/>\n<path d=\"M70 82H330V250H70Z\" fill=\"var(--in)\"/>\n<g clip-path=\"url(#c)\"><g id=\"water\"><path class=\"w2\" id=\"w2\" fill=\"var(--water)\"/><path class=\"w\" id=\"w1\" fill=\"var(--water)\" opacity=\".88\"/>\n<g transform=\"translate(250 0)\"><g class=\"g\"><path d=\"M-22-12H20L14 14H-16Z\" fill=\"#b3245c\"/><path d=\"M20-10l34-14\" stroke=\"#b3245c\" stroke-width=\"8\" stroke-linecap=\"round\"/><ellipse cx=\"-1\" cy=\"-12\" rx=\"21\" ry=\"5\" fill=\"#7d1840\"/></g></g></g></g>\n<path d=\"M70 120H330\" stroke=\"var(--hot)\" stroke-width=\"2\" stroke-dasharray=\"9 5\"/><text x=\"76\" y=\"115\" font-size=\"12\" fill=\"var(--ink)\">batas penuh</text>\n<path d=\"M330 120h-12M330 152h-7M330 185h-12M330 217h-7\" stroke=\"var(--ink)\" stroke-width=\"2\"/>\n<path id=\"stream\" d=\"M112 58V250\" stroke=\"var(--water)\" stroke-width=\"9\" opacity=\"0\"/>\n<path d=\"M20 34H112V56\" fill=\"none\" stroke=\"#b08a2e\" stroke-width=\"12\"/><path d=\"M66 34V18M52 18H80\" stroke=\"#b08a2e\" stroke-width=\"7\" stroke-linecap=\"round\"/>\n<rect x=\"190\" y=\"8\" width=\"54\" height=\"20\" rx=\"3\" fill=\"var(--ink)\"/><circle cx=\"204\" cy=\"30\" r=\"7\" fill=\"#777\"/><circle cx=\"230\" cy=\"30\" r=\"7\" fill=\"#777\"/>\n</svg>\n<div class=\"box\"><div class=\"row\"><div id=\"pct\">0%</div><div style=\"text-align:right\"><b id=\"state\">Normal</b><div id=\"h\">0 cm</div><small id=\"d\"></small></div></div>\n<p id=\"temp\"></p><p id=\"tw\" hidden></p><button id=\"mute\">Jeda alarm</button></div>\n<small style=\"display:block;text-align:center;opacity:.6;margin:14px 0\">SmartBath v7</small></div><section id=\"set\" hidden><h2>Pengaturan</h2><form id=\"f\" class=\"box\"><fieldset><legend>Ukuran bak (cm dari dasar bak)</legend><label>Tinggi sensor dari dasar<input name=\"sensorH\" type=\"number\" value=\"63\"></label><label>Tinggi air saat penuh (alarm bunyi)<input name=\"fullH\" type=\"number\" value=\"43\"></label><label>Alarm siaga lagi setelah air turun (cm)<input name=\"drop\" type=\"number\" value=\"5\"></label></fieldset><fieldset><legend>Alarm</legend><label>Jenis buzzer<select name=\"bz\"><option value=\"0\">Aktif (bunyi putus-putus)</option><option value=\"1\">Pasif (sirene niu-niu)</option></select></label><label>Bunyi lagi jika air naik (cm)<input name=\"rise\" type=\"number\" value=\"2\" ></label></fieldset><fieldset><legend>Tidur</legend><label><input type=\"checkbox\" name=\"sch\" style=\"width:auto\"> Pakai jadwal</label><label>Mulai tidur<input name=\"s1\" type=\"time\" value=\"22:00\"></label><label>Bangun<input name=\"s2\" type=\"time\" value=\"05:00\"></label><label>Zona waktu<select name=\"tz\"><option value=\"7\">WIB</option><option value=\"8\">WITA</option><option value=\"9\">WIT</option></select></label><label>Tahan tombol untuk tidur (detik)<input name=\"hold\" type=\"number\" value=\"5\" min=\"2\" max=\"9\"></label><label>Lama tidur manual (menit)<input name=\"man\" type=\"number\" value=\"60\" min=\"1\"></label><label>Cek air tiap (menit)<input name=\"chk\" type=\"number\" value=\"3\" min=\"1\" max=\"10\"></label><label>Dianggap berubah jika beda (cm)<input name=\"dlt\" type=\"number\" value=\"2\" min=\"1\" max=\"10\"></label></fieldset><fieldset><legend>Jaringan</legend><label>IP tetap alat (kosongkan untuk otomatis)<input name=\"sip\" placeholder=\"192.168.1.100\" inputmode=\"decimal\"></label><small>Alat meminta IP ini sendiri setelah tersambung ke Wi-Fi, tanpa pengaturan router. Harus satu jaringan dengan router (192.168.1.x) dan belum dipakai perangkat lain.</small></fieldset><fieldset><legend>Notifikasi aplikasi</legend><label>URL Worker<input name=\"url\" type=\"url\" placeholder=\"https://\u2026.workers.dev\"></label><label>Kunci alat<input name=\"key\" type=\"password\" placeholder=\"kosongkan jika tidak diubah\"></label><label>Alamat unduh APK<input name=\"apk\" type=\"url\" value=\"https://github.com/BaksoTumpah/SmartBath/releases/latest/download/SmartBath.apk\"></label><label>Peringatan hampir penuh pada tinggi air (cm)<input name=\"nearH\" type=\"number\" value=\"38\"></label></fieldset><fieldset><legend>WhatsApp (opsional)</legend><label>Token Fonnte<input name=\"token\" type=\"password\" placeholder=\"kosongkan jika tidak diubah\"></label><label>ID grup<input name=\"group\" placeholder=\"\u2026@g.us\"></label><button type=\"button\" class=\"alt\" id=\"find\">Cari ID grup</button><div id=\"groups\"></div></fieldset><fieldset><legend>Diagnosa sensor</legend><button type=\"button\" class=\"alt\" id=\"dg\">Uji sensor sekarang</button><pre id=\"dgo\" style=\"white-space:pre-wrap;font:inherit;margin:8px 0 0\"></pre></fieldset><fieldset><legend>Simpan</legend><label>PIN sekarang<input name=\"pin\" type=\"password\" inputmode=\"numeric\"></label><label>PIN baru (4-8 angka, opsional)<input name=\"newpin\" type=\"password\" inputmode=\"numeric\" pattern=\"[0-9]{4,8}\"></label><button>Simpan pengaturan</button><p id=\"msg\"></p></fieldset></form>\n<form id=\"ota\" class=\"box\"><h2>Update firmware</h2><label>File firmware.bin<input id=\"bin\" type=\"file\" required></label><label>PIN<input id=\"opin\" type=\"password\" required></label><button>Upload dan pasang</button><progress id=\"bar\" max=\"100\" value=\"0\" style=\"width:100%\"></progress><p id=\"omsg\">Jangan matikan alat selama proses.</p></form>\n<button class=\"alt\" onclick=\"location.hash=''\">Kembali</button></section>\n<section id=\"nt\" hidden><h2>Notifikasi</h2><div id=\"evl\" class=\"box\"></div><button id=\"tes\" class=\"alt\">Kirim notifikasi tes</button><p id=\"tmsg\"></p><button class=\"alt\" onclick=\"location.hash=''\">Kembali</button></section>\n<section id=\"cs\" hidden><h2>Koneksi server</h2><div class=\"box\"><label>Alamat server<input id=\"csrv\" placeholder=\"https://smartbath.NAMAMU.workers.dev\" autocapitalize=\"off\"></label><label>Sandi pemantau (WORKER_VIEW)<input id=\"cpw\" type=\"password\" placeholder=\"kosongkan jika tidak diubah\"></label><button id=\"csave\">Simpan dan sambungkan</button><p id=\"cmsg\"></p></div><button class=\"alt\" onclick=\"location.hash=''\">Kembali</button></section>\n</main><script>\nconst $=i=>document.getElementById(i);\nconst ON=!!document.querySelector('meta[name=online]'),BASE=localStorage.w||'',VH=()=>({'X-View':localStorage.k||''});\nlet DE=63,DF=20,DR=25;\nlet wave=a=>{let p='M0 0';for(let x=0;x<560;x+=80)p+=`q20 ${-a} 40 0t40 0`;return p+'V220H0Z'};\n$('w1').setAttribute('d',wave(7));$('w2').setAttribute('d',wave(-10));\nlet s={d:58,p:12,h:5,full:0,on:1,err:0},demo=0,ref=0,fail=0,y=250,last=0,dir=1,filled=0;\nlet wsk=null,wsRetry=0,lastAt=0,devOn=false;\nfunction wsSend(o){if(wsk&&wsk.readyState===1)wsk.send(JSON.stringify(o))}\nfunction apply(v,now){lastAt=Date.now()-(now-v.at);devOn=true;\n s={d:v.d,h:Math.max(0,v.e-v.d),p:Math.min(100,Math.max(0,(v.e-v.d)/(v.e-v.f)*100)),full:v.full,on:v.on,err:v.err,sw:v.sw,zz:0,t:v.t};\n if(v.ip&&$('lok'))$('lok').href='http://'+v.ip;tick();render()}\nfunction tick(){if(!ON||!wsk||wsk.readyState!==1)return;const a=lastAt?Math.round((Date.now()-lastAt)/1000):-1;\n $('conn').textContent=a<0?'Online, menunggu data alat\u2026':(a>30||!devOn)?'Alat offline atau tidur, terakhir '+new Date(lastAt).toLocaleTimeString('id'):'Online, data '+a+' detik lalu'}\nfunction connect(){const b=(BASE||location.origin).replace(/^http/,'ws');\n try{wsk=new WebSocket(b+'/ws?role=view')}catch(e){$('conn').textContent='Alamat server salah';return}\n wsk.onopen=()=>{wsRetry=0;wsk.send(JSON.stringify({auth:localStorage.k||''}));$('conn').textContent='Menyambung\u2026'};\n wsk.onmessage=e=>{let m;try{m=JSON.parse(e.data)}catch(x){return}\n  if(m.deny){$('login').hidden=false;$('conn').textContent='Masukkan sandi';wsk.onclose=null;return}\n  if(m.hello){$('login').hidden=true;devOn=!!m.dev;if(m.last)apply(m.last,m.now);else tick()}\n  if(m.s)apply(m.s,m.now);\n  if(m.dev===0){devOn=false;tick()}\n  if(m.r)$('conn').textContent='Alat menerima perintah';\n  if(m.events)showEv(m.events);\n  if(m.test!==undefined)$('tmsg').textContent=m.test==='ok'?'Terkirim ke FCM. Jika HP tidak berbunyi, cek pengaturan suara notifikasi SmartBath.':m.test};\n wsk.onclose=()=>{$('conn').textContent=wsRetry>=2?'Tidak bisa tersambung ke server. Buka \u2699 untuk memeriksa alamat dan sandi.':'Terputus, menyambung ulang\u2026';setTimeout(connect,Math.min(10000,1000*++wsRetry))};\n wsk.onerror=()=>{try{wsk.close()}catch(e){}}}\nsetInterval(tick,1000);\nasync function poll(){\n if(ON)return;\n if(!demo)try{const r=await fetch('/api/status',{signal:AbortSignal.timeout(1500)});if(!r.ok)throw 0;s=await r.json();fail=0;filled||fill();$('conn').textContent='Lokal, tersambung'}\n catch(e){if(++fail>2){if(!filled&&location.protocol!='http:')demo=1;$('conn').textContent=demo?'Simulasi':'Data alat tidak terbaca'}}\n if(demo){s.t=40+(Math.sin(Date.now()/20000)+1)*18;s.d+=dir*-.9;if(s.d<=DF-4)dir=-1;if(s.d>=DE-5)dir=1;s.h=DE-s.d;s.p=Math.min(100,s.h/(DE-DF)*100);if(s.d<=DF)s.full=1;if(s.d>=DR)s.full=0;if(!s.full)s.on=1;else if(!s.on){if(s.d>ref)ref=s.d;else if(ref-s.d>=2)s.on=1}}\n render();setTimeout(poll,350)}\nif(location.hostname=='192.168.4.1')$('dl').hidden=true; // mode AP: tanpa internet\nfunction fill(){filled=1;const c=s.cfg,f=$('f');if(c.apk)$('dl').href=c.apk;for(const k of['rise','group','s1','s2','tz','man','chk','dlt','hold','url','apk','bz','sip'])f.elements[k].value=c[k];f.elements.sensorH.value=c.empty;f.elements.fullH.value=c.empty-c.full;f.elements.drop.value=c.reset-c.full;f.elements.nearH.value=c.empty-c.near;f.elements.sch.checked=!!c.sch}\nfunction tempUI(){const t=s.t,e=$('temp'),w=$('tw');\n if(t==null||isNaN(t)||t<-100){e.textContent='';w.hidden=true;return}\n // dingin (biru) di 30 C, makin panas menuju merah di 70 C ke atas\n const k=Math.max(0,Math.min(1,(t-30)/40)),dark=matchMedia('(prefers-color-scheme:dark)').matches;\n e.textContent='Suhu chip '+t.toFixed(0)+' \u00b0C';\n e.style.color=t>=70?'#d4183f':'hsl('+Math.round(210-210*k)+' 78% '+(dark?64:30)+'%)';\n w.hidden=t<70;w.textContent=t>=85?'SANGAT PANAS! Matikan atau beri ventilasi sekarang.':'Suhu tinggi. Beri ventilasi atau jauhkan dari modul step-up.'}\nfunction render(){tempUI();document.body.className=s.full?'full':'';\n $('pct').textContent=Math.round(s.p)+'%';$('h').textContent=s.h.toFixed(1)+' cm';$('d').textContent='Jarak sensor '+s.d.toFixed(1)+' cm';\n $('state').textContent=s.zz?'Mode tidur':s.err?'Sensor bermasalah'+(s.sw?' ('+SW[s.sw]+')':''):s.full?(s.on?'Air penuh!':'Penuh, alarm dijeda'):'Siaga';\n $('mute').textContent='Jeda alarm';$('stream').setAttribute('opacity',s.p>last+.2?1:0);last=s.p}\n(function draw(){const t=250-Math.max(0,Math.min(100,s.p))*1.3;y+=(t-y)*.08;$('water').setAttribute('transform',`translate(0 ${y})`);requestAnimationFrame(draw)})();\n$('mute').onclick=async()=>{if(ON){wsSend({c:'pause'});$('conn').textContent='Perintah dikirim\u2026';return}if(demo){if(s.full&&s.on){s.on=0;ref=s.d;return render()}$('mute').textContent='Bip!';return}try{await fetch('/api/mute',{method:'POST'})}catch(e){$('conn').textContent='Perintah gagal terkirim'}};\n$('f').onsubmit=async e=>{e.preventDefault();const f=e.target,sh=+f.elements.sensorH.value,fh=+f.elements.fullH.value,dr=+f.elements.drop.value,nh=+f.elements.nearH.value;\n if(!(sh>10&&fh>0&&fh<sh-3&&dr>=1))return $('msg').textContent='Cek isian: tinggi air penuh harus lebih kecil dari tinggi sensor (minimal 3 cm) dan turun siaga minimal 1 cm.';\n if(demo){DE=sh;DF=sh-fh;DR=DF+dr;return $('msg').textContent='Mode simulasi: berlaku di simulasi ini saja, tidak dikirim ke alat.'}\n const d=new URLSearchParams(new FormData(f));d.set('empty',sh);d.set('full',sh-fh);d.set('reset',sh-fh+dr);d.set('near',sh-nh);\n try{const r=await fetch('/api/settings',{method:'POST',body:d});$('msg').textContent=await r.text();if(r.ok){filled=0;fail=0}}catch(x){$('msg').textContent='Gagal tersambung.'}};\n$('on').onclick=e=>{e.preventDefault();const u=$('f').url.value;if(u)location.href=u;else $('conn').textContent='Isi URL Worker di Pengaturan dulu'};\n$('find').onclick=async()=>{if(demo)return $('msg').textContent='Hanya bisa di halaman ESP32.';\n $('msg').textContent='Mencari, tunggu sebentar\u2026';\n try{const r=await fetch('/api/groups',{method:'POST',body:new URLSearchParams(new FormData($('f')))});const t=await r.text();if(!r.ok)throw t;const j=JSON.parse(t);if(!j.data)throw j.detail;\n $('groups').replaceChildren(...j.data.map(g=>{const b=document.createElement('button');b.type='button';b.className='alt';b.textContent=g.name;b.onclick=()=>{$('f').group.value=g.id;$('msg').textContent='Grup dipilih, tekan Simpan.'};return b}));$('msg').textContent='Pilih grup.'}\n catch(x){$('msg').textContent='Gagal: '+x}};\nconst route=()=>{const g=location.hash;$('set').hidden=g!='#pengaturan';$('nt').hidden=g!='#notifikasi';$('cs').hidden=g!='#koneksi';$('home').hidden=['#pengaturan','#notifikasi','#koneksi'].includes(g);if(g=='#notifikasi')loadEv();if(g=='#koneksi'){$('csrv').value=BASE;$('cmsg').textContent=''}};\naddEventListener('hashchange',route);route();$('gear').onclick=()=>location.hash=location.hash=='#pengaturan'?'':'pengaturan';$('bell').onclick=()=>location.hash=location.hash=='#notifikasi'?'':'notifikasi';\n$('ota').onsubmit=e=>{e.preventDefault();if(demo)return $('omsg').textContent='Hanya bisa di halaman ESP32.';\n const d=new FormData();d.append('fw',$('bin').files[0]);const x=new XMLHttpRequest();\n x.open('POST','/update?pin='+encodeURIComponent($('opin').value));\n x.upload.onprogress=v=>$('bar').value=v.loaded/v.total*100;\n x.onload=()=>$('omsg').textContent=x.responseText;x.onerror=()=>$('omsg').textContent='Koneksi terputus, coba lagi.';\n $('omsg').textContent='Mengunggah\u2026';x.send(d)};\nconst EVT={near:'Bak hampir penuh',full:'Bak sudah penuh',empty:'Air bak habis',sensor:'Sensor bermasalah',test:'Tes notifikasi',offline:'Server atau alat bermasalah',back:'Alat tersambung lagi'};\nfunction showEv(l){const box=$('evl');box.replaceChildren();\n if(!l.length){box.textContent='Belum ada notifikasi.';return}\n for(const e of l){const at=e.at||Date.now()-e.ago*1000,d=document.createElement('div'),b=document.createElement('b'),t2=document.createElement('small');\n  d.className='ev';b.textContent=EVT[e.t]||e.t;t2.textContent=new Date(at).toLocaleString('id');d.append(b,t2);box.append(d)}}\nasync function loadEv(){const box=$('evl');box.textContent='Memuat\u2026';\n if(ON){wsSend({c:'events'});return}\n try{let l;if(demo)l=[{t:'near',ago:900},{t:'full',ago:840},{t:'empty',ago:7200}];\n  else{const r=await fetch('/api/events');if(!r.ok)throw 0;l=await r.json()}\n  showEv(l)}catch(x){box.textContent='Tidak bisa memuat. Periksa koneksi.'}}\n$('tes').onclick=async()=>{const m=$('tmsg');if(demo)return m.textContent='Hanya bisa di alat atau halaman online.';\n if(ON){wsSend({c:'test'});m.textContent='Mengirim\u2026';setTimeout(loadEv,3000);return}\n try{const r=await fetch('/api/test',{method:'POST'});m.textContent=r.ok?'Tes diantrekan: alat mengirim ke server dalam beberapa detik. Cek HP dan riwayat.':'Gagal.';setTimeout(loadEv,6000)}catch(x){m.textContent='Gagal tersambung.'}};\nconst SW=['','ECHO tersangkut HIGH','tanpa pantulan','di luar jangkauan'];\n$('dg').onclick=async()=>{const o=$('dgo');if(demo)return o.textContent='Hanya bisa di halaman alat.';o.textContent='Mengukur\u2026';\n try{const d=await(await fetch('/api/diag')).json();\n  const tip=d.idle?'Kaki ECHO terbaca HIGH terus sebelum diukur. Periksa pembagi 1k/2k, korslet, atau salah pin.':d.us==0?'Tidak ada pantulan. Periksa daya 5V sensor, kabel TRIG dan ECHO, dan arah sensor.':(d.cm<2||d.cm>400)?'Pantulan di luar 2-400 cm. Periksa arah sensor dan panjang kabel.':'Sensor berfungsi.';\n  o.textContent='ECHO saat diam: '+(d.idle?'HIGH (salah)':'LOW (benar)')+'\\nWaktu pantulan: '+d.us+' mikrodetik\\nJarak: '+d.cm+' cm\\nBacaan berhasil: '+d.ok+', gagal: '+d.bad+'\\n'+tip}\n catch(e){o.textContent='Tidak bisa menghubungi alat.'}};\nif(ON){$('gear').onclick=()=>location.hash=location.hash=='#koneksi'?'':'koneksi';\n $('csave').onclick=()=>{const u=$('csrv').value.trim().replace(/\\/$/,'');\n  if(u&&!/^https?:\\/\\/[^ ]+$/.test(u))return $('cmsg').textContent='Alamat harus diawali https://';\n  if(u)localStorage.w=u;else localStorage.removeItem('w');\n  if($('cpw').value)localStorage.k=$('cpw').value;\n  $('cmsg').textContent='Tersimpan, menyambung ulang\u2026';location.hash='';location.reload()};\n $('dl').hidden=true;document.querySelector('.sw').innerHTML='<a id=\"lok\">Lokal</a><span class=\"on\">Online</span>';\n if(location.hostname.endsWith('web.app'))$('srv').hidden=false;\n $('go').onclick=()=>{localStorage.k=$('pw').value;if($('srv').value)localStorage.w=$('srv').value.trim().replace(/\\/$/,'');location.reload()}}\nif(ON)connect();\npoll();\n</script></body></html>\n";
const b64 = b => btoa(String.fromCharCode(...new Uint8Array(b))).replace(/\+/g,'-').replace(/\//g,'_').replace(/=+$/,'');
const enc = o => b64(new TextEncoder().encode(JSON.stringify(o)));
async function accessToken(sa){
  const t = Math.floor(Date.now()/1000);
  const data = enc({alg:'RS256',typ:'JWT'})+'.'+enc({iss:sa.client_email,scope:'https://www.googleapis.com/auth/firebase.messaging',aud:sa.token_uri,iat:t,exp:t+3600});
  const der = Uint8Array.from(atob(sa.private_key.replace(/-----[^-]+-----|\s/g,'')),c=>c.charCodeAt(0));
  const key = await crypto.subtle.importKey('pkcs8',der,{name:'RSASSA-PKCS1-v1_5',hash:'SHA-256'},false,['sign']);
  const sig = await crypto.subtle.sign('RSASSA-PKCS1-v1_5',key,new TextEncoder().encode(data));
  const r = await fetch(sa.token_uri,{method:'POST',body:new URLSearchParams({grant_type:'urn:ietf:params:oauth:grant-type:jwt-bearer',assertion:data+'.'+b64(sig)})});
  const j = await r.json();
  if(!j.access_token) throw new Error('token Google ditolak: '+(j.error_description||j.error||r.status));
  return j.access_token;
}
const MSG = {
  near:['Bak hampir penuh','Sebentar lagi penuh, cek keran.','bak_alarm2'],
  full:['Bak sudah penuh','Segera matikan keran.','bak_alarm2'],
  empty:['Air bak habis','Bak sudah kosong.','bak_info'],
  sensor:['Sensor bermasalah','Sensor tidak terbaca. Alarm air mungkin tidak akurat.','bak_info'],
  offline:['Server atau alat bermasalah','Tidak ada data dari alat lebih dari 5 menit. Cek listrik, Wi-Fi, dan internet rumah.','bak_info'],
  back:['Alat tersambung lagi','Data dari alat sudah masuk lagi.','bak_info'],
  test:['Tes notifikasi','Jika kamu mendengar suara, notifikasi bekerja.','bak_alarm2']
};
async function fcm(env, ev){
  if(env.DRYRUN) return {ok:true,status:200,text:async()=>'dry'};   // hanya untuk uji lokal
  const [title, body, channel] = MSG[ev], sa = JSON.parse(env.SA);
  return fetch(`https://fcm.googleapis.com/v1/projects/${sa.project_id}/messages:send`,{
    method:'POST', headers:{Authorization:'Bearer '+await accessToken(sa),'Content-Type':'application/json'},
    body:JSON.stringify({message:{topic:'bak',notification:{title,body},android:{priority:'HIGH',ttl:'300s',notification:{channel_id:channel}}}})});
}

// Satu objek pusat: alat dan semua penonton tersambung lewat WebSocket, data didorong seketika
export class Hub extends DurableObject {
  async load(){
    if(this.loaded) return;
    this.last = await this.ctx.storage.get('last') || null;
    this.flag = await this.ctx.storage.get('off') || false;
    this.events = await this.ctx.storage.get('events') || [];
    this.saved = 0; this.loaded = true;
  }
  tick(){ return +this.env.TICK || 60000; }
  stale(){ return +this.env.STALE || 300000; }
  open(tag, skip){ return this.ctx.getWebSockets(tag).filter(w => w !== skip); }
  viewers(skip){ return this.open('view', skip).filter(w => (w.deserializeAttachment()||{}).ok); }
  toDev(o){ const s = JSON.stringify(o); for(const w of this.open('dev')) try{ w.send(s) }catch(e){} }
  toViewers(o){ const s = JSON.stringify(o); for(const w of this.viewers()) try{ w.send(s) }catch(e){} }
  tellDev(skip){ this.toDev({v:this.viewers(skip).length}); }
  async arm(){ if(await this.ctx.storage.getAlarm() === null) await this.ctx.storage.setAlarm(Date.now()+this.tick()); }

  async fetch(req){
    const role = new URL(req.url).searchParams.get('role') === 'dev' ? 'dev' : 'view';
    const [client, server] = Object.values(new WebSocketPair());
    if(role === 'dev') for(const w of this.open('dev')) try{ w.close(1000,'koneksi baru') }catch(e){}
    this.ctx.acceptWebSocket(server, [role]);
    server.serializeAttachment({role, ok: role === 'dev'});   // kunci alat sudah diperiksa di Worker
    return new Response(null, {status:101, webSocket:client});
  }

  async notify(ev){
    await this.load();
    const now = Date.now(), prev = this.events.find(e => e.t === ev);
    if(ev === 'test' || !(prev && now-prev.at < 30000)){
      this.events.unshift({at:now,t:ev}); this.events = this.events.slice(0,30);
      await this.ctx.storage.put('events', this.events);
    }
    try{
      const r = await fcm(this.env, ev);
      return r.ok ? 'ok' : 'FCM menolak ('+r.status+'): '+(await r.text()).slice(0,200);
    }catch(e){ return 'Kesalahan: '+e.message }
  }

  async webSocketMessage(ws, raw){
    await this.load();
    let m; try{ m = JSON.parse(raw) }catch(e){ return }
    const a = ws.deserializeAttachment() || {};
    if(a.role === 'view'){
      if(!a.ok){
        if(m.auth && this.env.VIEW && m.auth === this.env.VIEW){
          a.ok = true; ws.serializeAttachment(a);
          ws.send(JSON.stringify({hello:1, now:Date.now(), last:this.last, dev:this.open('dev').length>0}));
          this.tellDev();
        } else { ws.send(JSON.stringify({deny:1})); try{ ws.close(4403,'sandi salah') }catch(e){} }
        return;
      }
      if(m.c === 'pause') this.toDev({c:'pause'});
      else if(m.c === 'events') ws.send(JSON.stringify({events:this.events}));
      else if(m.c === 'test') ws.send(JSON.stringify({test: await this.notify('test')}));
      return;
    }
    // pesan dari alat
    if(m.hi){ this.tellDev(); await this.arm(); }
    else if(m.r) this.toViewers({r:1});
    else if(m.s){
      const s = m.s, now = Date.now();
      s.at = now; s.su = s.sl > 0 ? now + s.sl*1000 : 0;
      this.last = s;
      this.toViewers({s, now});
      if(now - this.saved > 20000){ this.saved = now; await this.ctx.storage.put('last', s); }
      await this.arm();
      if(this.flag){ this.flag = false; await this.ctx.storage.delete('off'); await this.notify('back'); }
    }
    else if(m.ev && MSG[m.ev]){
      if(await this.notify(m.ev) === 'ok') ws.send(JSON.stringify({ack:m.ev}));
    }
  }

  async gone(ws){
    await this.load();
    const a = ws.deserializeAttachment() || {};
    try{ ws.close(1000,'selesai') }catch(e){}
    if(a.role === 'view') this.tellDev(ws);
    else if(this.open('dev', ws).length === 0){
      if(this.last) await this.ctx.storage.put('last', this.last);
      this.toViewers({dev:0});
      await this.arm();
    }
  }
  async webSocketClose(ws){ await this.gone(ws) }
  async webSocketError(ws){ await this.gone(ws) }

  // Dipanggil berkala: alat diam terlalu lama (selain tidur yang disengaja) = bermasalah
  async alarm(){
    await this.load();
    const now = Date.now(), l = this.last;
    if(!l) return;
    const sleeping = l.su && now < l.su + 300000;
    if(now - l.at > this.stale() && !sleeping && !this.flag){
      this.flag = true; await this.ctx.storage.put('off', true);
      await this.notify('offline');
      this.toViewers({dev:0});
      return;                       // berhenti memeriksa sampai alat kembali
    }
    await this.ctx.storage.setAlarm(now + this.tick());
  }
}

export default {
  async fetch(req, env){
    const u = new URL(req.url);
    if(u.pathname === '/ws'){
      if(req.headers.get('Upgrade') !== 'websocket') return new Response('butuh WebSocket',{status:426});
      if(u.searchParams.get('role') === 'dev' && (!env.KEY || req.headers.get('X-Key') !== env.KEY)) return new Response('ditolak',{status:403});
      return env.HUB.get(env.HUB.idFromName('bak')).fetch(req);
    }
    if(req.method === 'GET' && u.pathname === '/') return new Response(PAGE,{headers:{'Content-Type':'text/html;charset=utf-8','Cache-Control':'no-store'}});
    return new Response('tidak ada',{status:404});
  }
};
