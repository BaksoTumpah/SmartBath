#pragma once
#include <Arduino.h>
const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="id"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>SmartBath</title>
<meta name="claude:search" content="Dasbor pemantau tinggi air bak mandi dengan animasi bak, keran, gelombang, dan bebek karet. Ada tombol jeda alarm serta mode simulasi jika perangkat tidak tersambung.">
<style>
:root{--bg:#d6d2a4;--ink:#3b1f36;--panel:#e8e5c4;--water:#3e7c86;--hot:#b3245c;--wall:#97938a;--in:#bdb9ae}
@media(prefers-color-scheme:dark){:root{color-scheme:dark;--bg:#2b1a29;--ink:#e6e2b8;--panel:#3a2537;--wall:#77736c;--in:#54514c}}
body{margin:0;padding:env(safe-area-inset-top) 0 env(safe-area-inset-bottom);font:16px "Trebuchet MS",system-ui,sans-serif;background:var(--bg);color:var(--ink)}
main{max-width:520px;margin:auto;padding:18px}h1{font:700 1.5rem Georgia,serif;margin:0}
.row{display:flex;justify-content:space-between;align-items:end;gap:10px}
svg{width:100%;display:block;margin:8px 0}#pct{font:700 4.2rem/1 Georgia,serif}
.box{border-top:3px solid var(--ink);padding:12px 0;margin-top:8px}
button{font:inherit;font-weight:700;width:100%;padding:15px;margin-top:12px;border:2px solid var(--ink);border-radius:4px;background:var(--ink);color:var(--bg)}
button.alt{background:var(--panel);color:var(--ink)}
input{width:100%;box-sizing:border-box;padding:9px;margin:4px 0 10px;font:inherit;background:var(--panel);color:var(--ink);border:1px solid var(--ink);border-radius:2px}
.full{--water:#8a3f78}.full #state,.full #pct{color:var(--hot)}
.w{animation:w 4s linear infinite}.w2{animation:w 6s linear infinite reverse;opacity:.45}@keyframes w{to{transform:translateX(-80px)}}
#stream{stroke-dasharray:14 4;animation:s .35s linear infinite}@keyframes s{to{stroke-dashoffset:-18}}
.g{animation:g 3s ease-in-out infinite alternate}@keyframes g{from{transform:rotate(-7deg)}to{transform:rotate(7deg)}}
@media(prefers-reduced-motion:reduce){*{animation:none!important}}
button:disabled{opacity:.5}
#gear{width:48px;height:48px;padding:9px;margin:0;flex:none}#gear svg{margin:0}
fieldset{border:2px solid var(--ink);border-radius:4px;margin:0 0 14px;padding:10px 12px}legend{font:700 1.05rem Georgia,serif;padding:0 6px}select{width:100%;padding:9px;font:inherit}
.sw{display:flex;border:2px solid var(--ink);border-radius:4px;margin:10px 0}.sw>*{flex:1;text-align:center;padding:10px;color:var(--ink);text-decoration:none;font-weight:700}.sw>.on{background:var(--ink);color:var(--bg)}
.dl{display:block;text-align:center;padding:12px;margin:10px 0;border:2px dashed var(--ink);color:var(--ink);font-weight:700;text-decoration:none}
[hidden]{display:none!important}
#temp{margin:10px 0 0;font-weight:700;font-size:1.05rem}#tw{margin:4px 0 0;color:var(--hot);font-weight:700}
.ev{padding:8px 0;border-bottom:1px solid var(--ink)}.ev b{display:block}
#bell,#gear{width:48px;height:48px;padding:9px;margin:0;flex:none}
</style></head><body><main>
<div class="row"><div><h1>SmartBath</h1><small id="conn">Menyambung…</small></div><div style="display:flex;gap:8px"><button id="bell" aria-label="Notifikasi"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linejoin="round"><path d="M12 3a6 6 0 0 0-6 6v4l-2 3h16l-2-3V9a6 6 0 0 0-6-6zM10 19a2 2 0 0 0 4 0"/></svg></button><button id="gear" aria-label="Pengaturan"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="8" fill="none" stroke="currentColor" stroke-width="4" stroke-dasharray="3.3 2.98"/><circle cx="12" cy="12" r="5" fill="none" stroke="currentColor" stroke-width="3"/></svg></button></div></div><div id="home"><div id="login" hidden><input id="srv" placeholder="Alamat server (https://….workers.dev)" hidden><input id="pw" type="password" placeholder="Sandi pemantau"><button id="go">Masuk</button></div><a class="dl" id="dl" href="https://github.com/BaksoTumpah/SmartBath/releases/latest/download/SmartBath.apk">Unduh aplikasi SmartBath<br><small>butuh internet; tanpa internet, buka halaman ini lewat Chrome</small></a><nav class="sw"><span class="on">Lokal</span><a href="#" id="on">Online</a></nav>
<svg viewBox="0 0 400 290" role="img" aria-label="Bak mandi semen dan tinggi airnya">
<defs><filter id="n" x="0" y="0" width="100%" height="100%"><feTurbulence baseFrequency=".8" numOctaves="2"/><feColorMatrix values="0 0 0 0 .2 0 0 0 0 .18 0 0 0 0 .16 0 0 0 .5 0"/><feComposite in2="SourceGraphic" operator="in"/></filter><clipPath id="c"><path d="M70 82H330V250H70Z"/></clipPath></defs>
<path d="M44 82L70 56H382L356 82Z" fill="var(--wall)"/><path d="M356 82L382 56V244L356 270Z" fill="#6f6b64"/>
<path d="M70 82L88 64H356L330 82Z" fill="var(--in)"/>
<path d="M44 82H356V270H44Z" fill="var(--wall)"/><path d="M44 82H356V270H44Z" filter="url(#n)"/>
<path d="M70 82H330V250H70Z" fill="var(--in)"/>
<g clip-path="url(#c)"><g id="water"><path class="w2" id="w2" fill="var(--water)"/><path class="w" id="w1" fill="var(--water)" opacity=".88"/>
<g transform="translate(250 0)"><g class="g"><path d="M-22-12H20L14 14H-16Z" fill="#b3245c"/><path d="M20-10l34-14" stroke="#b3245c" stroke-width="8" stroke-linecap="round"/><ellipse cx="-1" cy="-12" rx="21" ry="5" fill="#7d1840"/></g></g></g></g>
<path d="M70 120H330" stroke="var(--hot)" stroke-width="2" stroke-dasharray="9 5"/><text x="76" y="115" font-size="12" fill="var(--ink)">batas penuh</text>
<path d="M330 120h-12M330 152h-7M330 185h-12M330 217h-7" stroke="var(--ink)" stroke-width="2"/>
<path id="stream" d="M112 58V250" stroke="var(--water)" stroke-width="9" opacity="0"/>
<path d="M20 34H112V56" fill="none" stroke="#b08a2e" stroke-width="12"/><path d="M66 34V18M52 18H80" stroke="#b08a2e" stroke-width="7" stroke-linecap="round"/>
<rect x="190" y="8" width="54" height="20" rx="3" fill="var(--ink)"/><circle cx="204" cy="30" r="7" fill="#777"/><circle cx="230" cy="30" r="7" fill="#777"/>
</svg>
<div class="box"><div class="row"><div id="pct">0%</div><div style="text-align:right"><b id="state">Normal</b><div id="h">0 cm</div><small id="d"></small></div></div>
<p id="temp"></p><p id="tw" hidden></p><button id="mute">Jeda alarm</button></div>
<small style="display:block;text-align:center;opacity:.6;margin:14px 0">SmartBath v7</small></div><section id="set" hidden><h2>Pengaturan</h2><form id="f" class="box"><fieldset><legend>Ukuran bak (cm dari dasar bak)</legend><label>Tinggi sensor dari dasar<input name="sensorH" type="number" value="63"></label><label>Tinggi air saat penuh (alarm bunyi)<input name="fullH" type="number" value="43"></label><label>Alarm siaga lagi setelah air turun (cm)<input name="drop" type="number" value="5"></label></fieldset><fieldset><legend>Alarm</legend><label>Jenis buzzer<select name="bz"><option value="0">Aktif (bunyi putus-putus)</option><option value="1">Pasif (sirene niu-niu)</option></select></label><label>Bunyi lagi jika air naik (cm)<input name="rise" type="number" value="2" ></label></fieldset><fieldset><legend>Tidur</legend><label><input type="checkbox" name="sch" style="width:auto"> Pakai jadwal</label><label>Mulai tidur<input name="s1" type="time" value="22:00"></label><label>Bangun<input name="s2" type="time" value="05:00"></label><label>Zona waktu<select name="tz"><option value="7">WIB</option><option value="8">WITA</option><option value="9">WIT</option></select></label><label>Tahan tombol untuk tidur (detik)<input name="hold" type="number" value="5" min="2" max="9"></label><label>Lama tidur manual (menit)<input name="man" type="number" value="60" min="1"></label><label>Cek air tiap (menit)<input name="chk" type="number" value="3" min="1" max="10"></label><label>Dianggap berubah jika beda (cm)<input name="dlt" type="number" value="2" min="1" max="10"></label></fieldset><fieldset><legend>Jaringan</legend><label>IP tetap alat (kosongkan untuk otomatis)<input name="sip" placeholder="192.168.1.100" inputmode="decimal"></label><small>Alat meminta IP ini sendiri setelah tersambung ke Wi-Fi, tanpa pengaturan router. Harus satu jaringan dengan router (192.168.1.x) dan belum dipakai perangkat lain.</small></fieldset><fieldset><legend>Notifikasi aplikasi</legend><label>URL Worker<input name="url" type="url" placeholder="https://….workers.dev"></label><label>Kunci alat<input name="key" type="password" placeholder="kosongkan jika tidak diubah"></label><label>Alamat unduh APK<input name="apk" type="url" value="https://github.com/BaksoTumpah/SmartBath/releases/latest/download/SmartBath.apk"></label><label>Peringatan hampir penuh pada tinggi air (cm)<input name="nearH" type="number" value="38"></label></fieldset><fieldset><legend>WhatsApp (opsional)</legend><label>Token Fonnte<input name="token" type="password" placeholder="kosongkan jika tidak diubah"></label><label>ID grup<input name="group" placeholder="…@g.us"></label><button type="button" class="alt" id="find">Cari ID grup</button><div id="groups"></div></fieldset><fieldset><legend>Diagnosa sensor</legend><button type="button" class="alt" id="dg">Uji sensor sekarang</button><pre id="dgo" style="white-space:pre-wrap;font:inherit;margin:8px 0 0"></pre></fieldset><fieldset><legend>Simpan</legend><label>PIN sekarang<input name="pin" type="password" inputmode="numeric"></label><label>PIN baru (4-8 angka, opsional)<input name="newpin" type="password" inputmode="numeric" pattern="[0-9]{4,8}"></label><button>Simpan pengaturan</button><p id="msg"></p></fieldset></form>
<form id="ota" class="box"><h2>Update firmware</h2><label>File firmware.bin<input id="bin" type="file" required></label><label>PIN<input id="opin" type="password" required></label><button>Upload dan pasang</button><progress id="bar" max="100" value="0" style="width:100%"></progress><p id="omsg">Jangan matikan alat selama proses.</p></form>
<button class="alt" onclick="location.hash=''">Kembali</button></section>
<section id="nt" hidden><h2>Notifikasi</h2><div id="evl" class="box"></div><button id="tes" class="alt">Kirim notifikasi tes</button><p id="tmsg"></p><button class="alt" onclick="location.hash=''">Kembali</button></section>
<section id="cs" hidden><h2>Koneksi server</h2><div class="box"><label>Alamat server<input id="csrv" placeholder="https://smartbath.NAMAMU.workers.dev" autocapitalize="off"></label><label>Sandi pemantau (WORKER_VIEW)<input id="cpw" type="password" placeholder="kosongkan jika tidak diubah"></label><button id="csave">Simpan dan sambungkan</button><p id="cmsg"></p></div><button class="alt" onclick="location.hash=''">Kembali</button></section>
</main><script>
const $=i=>document.getElementById(i);
const ON=!!document.querySelector('meta[name=online]'),BASE=localStorage.w||'',VH=()=>({'X-View':localStorage.k||''});
let DE=63,DF=20,DR=25;
let wave=a=>{let p='M0 0';for(let x=0;x<560;x+=80)p+=`q20 ${-a} 40 0t40 0`;return p+'V220H0Z'};
$('w1').setAttribute('d',wave(7));$('w2').setAttribute('d',wave(-10));
let s={d:58,p:12,h:5,full:0,on:1,err:0},demo=0,ref=0,fail=0,y=250,last=0,dir=1,filled=0;
let wsk=null,wsRetry=0,lastAt=0,devOn=false;
function wsSend(o){if(wsk&&wsk.readyState===1)wsk.send(JSON.stringify(o))}
function apply(v,now){lastAt=Date.now()-(now-v.at);devOn=true;
 s={d:v.d,h:Math.max(0,v.e-v.d),p:Math.min(100,Math.max(0,(v.e-v.d)/(v.e-v.f)*100)),full:v.full,on:v.on,err:v.err,sw:v.sw,zz:0,t:v.t};
 if(v.ip&&$('lok'))$('lok').href='http://'+v.ip;tick();render()}
function tick(){if(!ON||!wsk||wsk.readyState!==1)return;const a=lastAt?Math.round((Date.now()-lastAt)/1000):-1;
 $('conn').textContent=a<0?'Online, menunggu data alat…':(a>30||!devOn)?'Alat offline atau tidur, terakhir '+new Date(lastAt).toLocaleTimeString('id'):'Online, data '+a+' detik lalu'}
function connect(){const b=(BASE||location.origin).replace(/^http/,'ws');
 try{wsk=new WebSocket(b+'/ws?role=view')}catch(e){$('conn').textContent='Alamat server salah';return}
 wsk.onopen=()=>{wsRetry=0;wsk.send(JSON.stringify({auth:localStorage.k||''}));$('conn').textContent='Menyambung…'};
 wsk.onmessage=e=>{let m;try{m=JSON.parse(e.data)}catch(x){return}
  if(m.deny){$('login').hidden=false;$('conn').textContent='Masukkan sandi';wsk.onclose=null;return}
  if(m.hello){$('login').hidden=true;devOn=!!m.dev;if(m.last)apply(m.last,m.now);else tick()}
  if(m.s)apply(m.s,m.now);
  if(m.dev===0){devOn=false;tick()}
  if(m.r)$('conn').textContent='Alat menerima perintah';
  if(m.events)showEv(m.events);
  if(m.test!==undefined)$('tmsg').textContent=m.test==='ok'?'Terkirim ke FCM. Jika HP tidak berbunyi, cek pengaturan suara notifikasi SmartBath.':m.test};
 wsk.onclose=()=>{$('conn').textContent=wsRetry>=2?'Tidak bisa tersambung ke server. Buka ⚙ untuk memeriksa alamat dan sandi.':'Terputus, menyambung ulang…';setTimeout(connect,Math.min(10000,1000*++wsRetry))};
 wsk.onerror=()=>{try{wsk.close()}catch(e){}}}
setInterval(tick,1000);
async function poll(){
 if(ON)return;
 if(!demo)try{const r=await fetch('/api/status',{signal:AbortSignal.timeout(1500)});if(!r.ok)throw 0;s=await r.json();fail=0;filled||fill();$('conn').textContent='Lokal, tersambung'}
 catch(e){if(++fail>2){if(!filled&&location.protocol!='http:')demo=1;$('conn').textContent=demo?'Simulasi':'Data alat tidak terbaca'}}
 if(demo){s.t=40+(Math.sin(Date.now()/20000)+1)*18;s.d+=dir*-.9;if(s.d<=DF-4)dir=-1;if(s.d>=DE-5)dir=1;s.h=DE-s.d;s.p=Math.min(100,s.h/(DE-DF)*100);if(s.d<=DF)s.full=1;if(s.d>=DR)s.full=0;if(!s.full)s.on=1;else if(!s.on){if(s.d>ref)ref=s.d;else if(ref-s.d>=2)s.on=1}}
 render();setTimeout(poll,350)}
if(location.hostname=='192.168.4.1')$('dl').hidden=true; // mode AP: tanpa internet
function fill(){filled=1;const c=s.cfg,f=$('f');if(c.apk)$('dl').href=c.apk;for(const k of['rise','group','s1','s2','tz','man','chk','dlt','hold','url','apk','bz','sip'])f.elements[k].value=c[k];f.elements.sensorH.value=c.empty;f.elements.fullH.value=c.empty-c.full;f.elements.drop.value=c.reset-c.full;f.elements.nearH.value=c.empty-c.near;f.elements.sch.checked=!!c.sch}
function tempUI(){const t=s.t,e=$('temp'),w=$('tw');
 if(t==null||isNaN(t)||t<-100){e.textContent='';w.hidden=true;return}
 // dingin (biru) di 30 C, makin panas menuju merah di 70 C ke atas
 const k=Math.max(0,Math.min(1,(t-30)/40)),dark=matchMedia('(prefers-color-scheme:dark)').matches;
 e.textContent='Suhu chip '+t.toFixed(0)+' °C';
 e.style.color=t>=70?'#d4183f':'hsl('+Math.round(210-210*k)+' 78% '+(dark?64:30)+'%)';
 w.hidden=t<70;w.textContent=t>=85?'SANGAT PANAS! Matikan atau beri ventilasi sekarang.':'Suhu tinggi. Beri ventilasi atau jauhkan dari modul step-up.'}
function render(){tempUI();document.body.className=s.full?'full':'';
 $('pct').textContent=Math.round(s.p)+'%';$('h').textContent=s.h.toFixed(1)+' cm';$('d').textContent='Jarak sensor '+s.d.toFixed(1)+' cm';
 $('state').textContent=s.zz?'Mode tidur':s.err?'Sensor bermasalah'+(s.sw?' ('+SW[s.sw]+')':''):s.full?(s.on?'Air penuh!':'Penuh, alarm dijeda'):'Siaga';
 $('mute').textContent='Jeda alarm';$('stream').setAttribute('opacity',s.p>last+.2?1:0);last=s.p}
(function draw(){const t=250-Math.max(0,Math.min(100,s.p))*1.3;y+=(t-y)*.08;$('water').setAttribute('transform',`translate(0 ${y})`);requestAnimationFrame(draw)})();
$('mute').onclick=async()=>{if(ON){wsSend({c:'pause'});$('conn').textContent='Perintah dikirim…';return}if(demo){if(s.full&&s.on){s.on=0;ref=s.d;return render()}$('mute').textContent='Bip!';return}try{await fetch('/api/mute',{method:'POST'})}catch(e){$('conn').textContent='Perintah gagal terkirim'}};
$('f').onsubmit=async e=>{e.preventDefault();const f=e.target,sh=+f.elements.sensorH.value,fh=+f.elements.fullH.value,dr=+f.elements.drop.value,nh=+f.elements.nearH.value;
 if(!(sh>10&&fh>0&&fh<sh-3&&dr>=1))return $('msg').textContent='Cek isian: tinggi air penuh harus lebih kecil dari tinggi sensor (minimal 3 cm) dan turun siaga minimal 1 cm.';
 if(demo){DE=sh;DF=sh-fh;DR=DF+dr;return $('msg').textContent='Mode simulasi: berlaku di simulasi ini saja, tidak dikirim ke alat.'}
 const d=new URLSearchParams(new FormData(f));d.set('empty',sh);d.set('full',sh-fh);d.set('reset',sh-fh+dr);d.set('near',sh-nh);
 try{const r=await fetch('/api/settings',{method:'POST',body:d});$('msg').textContent=await r.text();if(r.ok){filled=0;fail=0}}catch(x){$('msg').textContent='Gagal tersambung.'}};
$('on').onclick=e=>{e.preventDefault();const u=$('f').url.value;if(u)location.href=u;else $('conn').textContent='Isi URL Worker di Pengaturan dulu'};
$('find').onclick=async()=>{if(demo)return $('msg').textContent='Hanya bisa di halaman ESP32.';
 $('msg').textContent='Mencari, tunggu sebentar…';
 try{const r=await fetch('/api/groups',{method:'POST',body:new URLSearchParams(new FormData($('f')))});const t=await r.text();if(!r.ok)throw t;const j=JSON.parse(t);if(!j.data)throw j.detail;
 $('groups').replaceChildren(...j.data.map(g=>{const b=document.createElement('button');b.type='button';b.className='alt';b.textContent=g.name;b.onclick=()=>{$('f').group.value=g.id;$('msg').textContent='Grup dipilih, tekan Simpan.'};return b}));$('msg').textContent='Pilih grup.'}
 catch(x){$('msg').textContent='Gagal: '+x}};
const route=()=>{const g=location.hash;$('set').hidden=g!='#pengaturan';$('nt').hidden=g!='#notifikasi';$('cs').hidden=g!='#koneksi';$('home').hidden=['#pengaturan','#notifikasi','#koneksi'].includes(g);if(g=='#notifikasi')loadEv();if(g=='#koneksi'){$('csrv').value=BASE;$('cmsg').textContent=''}};
addEventListener('hashchange',route);route();$('gear').onclick=()=>location.hash=location.hash=='#pengaturan'?'':'pengaturan';$('bell').onclick=()=>location.hash=location.hash=='#notifikasi'?'':'notifikasi';
$('ota').onsubmit=e=>{e.preventDefault();if(demo)return $('omsg').textContent='Hanya bisa di halaman ESP32.';
 const d=new FormData();d.append('fw',$('bin').files[0]);const x=new XMLHttpRequest();
 x.open('POST','/update?pin='+encodeURIComponent($('opin').value));
 x.upload.onprogress=v=>$('bar').value=v.loaded/v.total*100;
 x.onload=()=>$('omsg').textContent=x.responseText;x.onerror=()=>$('omsg').textContent='Koneksi terputus, coba lagi.';
 $('omsg').textContent='Mengunggah…';x.send(d)};
const EVT={near:'Bak hampir penuh',full:'Bak sudah penuh',empty:'Air bak habis',sensor:'Sensor bermasalah',test:'Tes notifikasi',offline:'Server atau alat bermasalah',back:'Alat tersambung lagi'};
function showEv(l){const box=$('evl');box.replaceChildren();
 if(!l.length){box.textContent='Belum ada notifikasi.';return}
 for(const e of l){const at=e.at||Date.now()-e.ago*1000,d=document.createElement('div'),b=document.createElement('b'),t2=document.createElement('small');
  d.className='ev';b.textContent=EVT[e.t]||e.t;t2.textContent=new Date(at).toLocaleString('id');d.append(b,t2);box.append(d)}}
async function loadEv(){const box=$('evl');box.textContent='Memuat…';
 if(ON){wsSend({c:'events'});return}
 try{let l;if(demo)l=[{t:'near',ago:900},{t:'full',ago:840},{t:'empty',ago:7200}];
  else{const r=await fetch('/api/events');if(!r.ok)throw 0;l=await r.json()}
  showEv(l)}catch(x){box.textContent='Tidak bisa memuat. Periksa koneksi.'}}
$('tes').onclick=async()=>{const m=$('tmsg');if(demo)return m.textContent='Hanya bisa di alat atau halaman online.';
 if(ON){wsSend({c:'test'});m.textContent='Mengirim…';setTimeout(loadEv,3000);return}
 try{const r=await fetch('/api/test',{method:'POST'});m.textContent=r.ok?'Tes diantrekan: alat mengirim ke server dalam beberapa detik. Cek HP dan riwayat.':'Gagal.';setTimeout(loadEv,6000)}catch(x){m.textContent='Gagal tersambung.'}};
const SW=['','ECHO tersangkut HIGH','tanpa pantulan','di luar jangkauan'];
$('dg').onclick=async()=>{const o=$('dgo');if(demo)return o.textContent='Hanya bisa di halaman alat.';o.textContent='Mengukur…';
 try{const d=await(await fetch('/api/diag')).json();
  const tip=d.idle?'Kaki ECHO terbaca HIGH terus sebelum diukur. Periksa pembagi 1k/2k, korslet, atau salah pin.':d.us==0?'Tidak ada pantulan. Periksa daya 5V sensor, kabel TRIG dan ECHO, dan arah sensor.':(d.cm<2||d.cm>400)?'Pantulan di luar 2-400 cm. Periksa arah sensor dan panjang kabel.':'Sensor berfungsi.';
  o.textContent='ECHO saat diam: '+(d.idle?'HIGH (salah)':'LOW (benar)')+'\nWaktu pantulan: '+d.us+' mikrodetik\nJarak: '+d.cm+' cm\nBacaan berhasil: '+d.ok+', gagal: '+d.bad+'\n'+tip}
 catch(e){o.textContent='Tidak bisa menghubungi alat.'}};
if(ON){$('gear').onclick=()=>location.hash=location.hash=='#koneksi'?'':'koneksi';
 $('csave').onclick=()=>{const u=$('csrv').value.trim().replace(/\/$/,'');
  if(u&&!/^https?:\/\/[^ ]+$/.test(u))return $('cmsg').textContent='Alamat harus diawali https://';
  if(u)localStorage.w=u;else localStorage.removeItem('w');
  if($('cpw').value)localStorage.k=$('cpw').value;
  $('cmsg').textContent='Tersimpan, menyambung ulang…';location.hash='';location.reload()};
 $('dl').hidden=true;document.querySelector('.sw').innerHTML='<a id="lok">Lokal</a><span class="on">Online</span>';
 if(location.hostname.endsWith('web.app'))$('srv').hidden=false;
 $('go').onclick=()=>{localStorage.k=$('pw').value;if($('srv').value)localStorage.w=$('srv').value.trim().replace(/\/$/,'');location.reload()}}
if(ON)connect();
poll();
</script></body></html>
)HTML";
