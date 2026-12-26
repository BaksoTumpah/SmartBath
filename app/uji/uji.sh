#!/bin/bash
# Uji aplikasi di emulator: menimpa versi lama, halaman dari APK, pindah ke online, dan tombol-tombolnya
set -euo pipefail
P=id.smartbak.smartbak
mkdir -p hasil
foto(){ adb exec-out screencap -p > "hasil/$1.png"; }
# hasil ditulis ke berkas dulu: grep -q yang berhenti cepat di pipa dianggap gagal oleh pipefail
ui(){ adb shell rm -f /sdcard/u.xml; adb shell uiautomator dump /sdcard/u.xml >/dev/null 2>&1 || true; { adb shell cat /sdcard/u.xml 2>/dev/null || true; } | tr '>' '\n' > hasil/ui.xml; }
diag(){
  echo "--- jendela aktif"; adb shell dumpsys window | grep -E "mCurrentFocus|mFocusedApp" || true; adb shell pidof $P || echo "proses tidak ada"
  echo "--- uiautomator"; adb shell uiautomator dump /sdcard/d.xml 2>&1 | tail -3 || true
  echo "--- teks di layar"; grep -oE '(text|content-desc)="[^"]+"' hasil/ui.xml | head -60 || true
  echo "--- permintaan ke alat"; head -20 hasil/lokal.log || true
  echo "--- ke server"; head -10 hasil/online.log || true
  echo "--- log aplikasi"; adb logcat -d | grep -E "chromium|AndroidRuntime|CONSOLE|smartbak|FirebaseApp|FirebaseMessaging" | tail -40 || true
}
ada(){ for i in $(seq 1 15); do ui; grep -qF "$1" hasil/ui.xml && return 0; sleep 2; done; echo "GAGAL: '$1' tidak tampil"; foto gagal; diag; return 1; }
js(){ python3 app/uji/js.py "$1"; }
# tunggu sampai ekspresi JavaScript di halaman bernilai true
benar(){
  for i in $(seq 1 20); do [ "$(js "!!($1)" 2>/dev/null || true)" = true ] && return 0; sleep 2; done
  echo "GAGAL: $1"; foto gagal; js "location.href+' | '+document.body.innerText.slice(0,600)" || true; diag; return 1
}
# hentikan animasi agar uiautomator bisa membaca dialog Android
diam(){ js "window.requestAnimationFrame=()=>0;document.head.insertAdjacentHTML('beforeend','<style>*{animation:none!important;transition:none!important}</style>');1" >/dev/null; sleep 2; }
hidup(){
  adb logcat -d > hasil/logcat.txt
  if grep -A20 "FATAL EXCEPTION" hasil/logcat.txt | grep -q "$P"; then echo "GAGAL: aplikasi crash"; grep -A30 "FATAL EXCEPTION" hasil/logcat.txt; exit 1; fi
  adb shell pidof $P >/dev/null || { echo "GAGAL: aplikasi mati"; exit 1; }
}

adb root; adb wait-for-device
# emulator CI lambat: sembunyikan dialog "isn't responding" milik sistem agar tidak menutupi aplikasi
adb shell settings put global hide_error_dialogs 1
sleep 45
adb shell am broadcast -a android.intent.action.CLOSE_SYSTEM_DIALOGS >/dev/null || true
adb install lama.apk
D=/data/data/$P
cat > prefs.xml <<X
<?xml version='1.0' encoding='utf-8' standalone='yes' ?>
<map>
  <string name="flutter.ip">10.0.2.2:8080</string>
  <string name="flutter.online">http://10.0.2.2:8081</string>
  <boolean name="flutter.mode" value="false" />
</map>
X
U=$(adb shell stat -c %u $D | tr -d '\r')
adb shell mkdir -p $D/shared_prefs
adb push prefs.xml $D/shared_prefs/FlutterSharedPreferences.xml
adb shell chown -R $U:$U $D/shared_prefs; adb shell restorecon -R $D
echo "== timpa versi lama"; adb install -r SmartBath.apk
adb shell dumpsys package $P | grep -E "versionName|versionCode"

python3 app/uji/alat.py 8080 > hasil/lokal.log & A=$!
python3 app/uji/alat.py 8081 > hasil/online.log & B=$!
trap 'kill $A $B 2>/dev/null || true' EXIT
adb logcat -c
adb shell am start -W -n $P/.MainActivity
echo "== lokal: halaman dari APK, data dari alat"
benar "document.getElementById('pct').textContent=='Tinggi air 30,0 cm'"
benar "document.getElementById('conn').textContent=='Lokal, tersambung'"
foto 1-lokal; hidup
grep -q "REQ /api/status" hasil/lokal.log
if grep -qE "^REQ / $" hasil/lokal.log; then echo "GAGAL: halaman lokal diambil dari alat"; exit 1; fi
echo "== pendaftaran notifikasi"
for i in $(seq 1 30); do adb logcat -d -s SmartBath | grep -q "langganan notifikasi" && break; sleep 3; done
adb logcat -d -s SmartBath | grep "langganan notifikasi" || { echo "GAGAL: tidak ada jawaban pendaftaran notifikasi"; diag; exit 1; }
adb logcat -d -s SmartBath | grep -q "langganan notifikasi: true" || { echo "GAGAL: pendaftaran notifikasi ditolak"; exit 1; }
echo "== pengaturan, lalu tombol kembali Android"
benar "document.getElementById('appaddr') && !document.querySelector('.dl:not([hidden])')"
js "document.getElementById('gear').click()" >/dev/null
benar "!document.getElementById('set').hidden && document.getElementById('f').elements.bak.value=='55' && document.getElementById('f').elements.ring.value=='77'"; foto 2-pengaturan
adb shell input keyevent 4; benar "!document.getElementById('home').hidden && location.hash.length<2"; hidup
echo "== dialog alamat"
diam
js "document.getElementById('appaddr').click()" >/dev/null
ada "Alamat server online"; ada "10.0.2.2:8080"; foto 3-alamat
adb shell input keyevent 4; sleep 2; hidup
echo "== alat mati: pindah ke online"
kill $A; adb shell am force-stop $P; adb shell am start -W -n $P/.MainActivity
for i in $(seq 1 30); do grep -q "websocket" hasil/online.log && break; sleep 2; done
grep -q "websocket" hasil/online.log
if grep -qE "^REQ / $" hasil/online.log; then echo "GAGAL: halaman online diambil dari server"; exit 1; fi
foto 4-online; hidup
echo "== alat dan server mati: aplikasi tetap terbuka"
kill $B; adb shell am force-stop $P; adb shell am start -W -n $P/.MainActivity
benar "document.getElementById('state').textContent=='Tidak tersambung'"; sleep 20
benar "document.getElementById('state').textContent=='Tidak tersambung'"; foto 5-putus; hidup
echo "SEMUA UJI LULUS"
