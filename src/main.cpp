#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebSocketsClient.h>
#include <Preferences.h>
#include <Update.h>
#include <HTTPUpdate.h>
#include <esp_task_wdt.h>
#include <esp_sleep.h>
#include <soc/gpio_reg.h>
#include <algorithm>
#include "page.h"
#include "certs.h"

const int TRIG=6, ECHO=7, BUZ=4, BTN=5, LED=10;
// Sensor paku (resistansi): paku bersama di PAKU_KIRIM, paku penanda penuh di PAKU_BACA dengan 10k ke GND.
// Daya hanya diberikan sesaat saat membaca agar paku tidak cepat berkarat.
const int PAKU_KIRIM=3, PAKU_BACA=1;  // GPIO1 = ADC1, aman dipakai bersama Wi-Fi
bool pakuOn=false;                    // diaktifkan di Pengaturan setelah paku terpasang
int pakuAmbang=500;                   // nilai ADC minimal agar dianggap terendam
bool usFull=false, pakuFull=false;    // penuh menurut ultrasonik / sensor paku; full = salah satunya
int pakuNilai=0;                      // bacaan terakhir (untuk tampilan)
uint32_t pakuSejak=0;                 // kapan sensor paku mulai menyatakan penuh
bool pakuSudahJeda=false;             // jeda otomatis sensor paku cukup sekali per kejadian
extern volatile bool wsForce;
const int BOOTBTN=9;                  // tombol BOOT di papan: tahan 10 detik = hapus PIN dan Wi-Fi
RTC_DATA_ATTR bool mati=false;        // "Matikan daya": hanya menunggu sentuhan 5 detik. Cabut-colok listrik juga menyalakan lagi
bool bisu=false; uint32_t mintaMati=0;  // bisu: buzzer alarm dimatikan, pemantauan dan notifikasi tetap jalan
RTC_DATA_ATTR bool sentuh=false;      // true: sensor sentuh TTP223 (aktif HIGH), false: tombol tekan ke GND
inline bool ditekan(){ return digitalRead(BTN)==(sentuh?HIGH:LOW); }
void tungguLepas(){ uint32_t t=millis(); while(ditekan() && millis()-t<5000) delay(10); }   // sensor basah tidak boleh membuat alat macet
String pinCode="110610";           // bisa diganti di Pengaturan
volatile bool remotePause=false, remoteRing=false;
bool manualRing=false, beepNear=false;   // alarm yang dibunyikan dari dashboard; bip hampir penuh sedang aktif
uint32_t manualT0=0; int snzLeft=0;      // snzLeft: sisa detik snooze
// Update otomatis dari GitHub. upState: 1 memeriksa, 2 mengunduh, 3 terpasang (restart), 4 sudah terbaru, 5 gagal, 6 ditunda
volatile int upState=0, upPct=0; volatile bool remoteUpdate=false;

WebServer server(80);
float chipT(){ float t=temperatureRead(); return isfinite(t) ? t : -999; }
bool passive=false;
String sip="192.168.1.100";     // IP tetap yang diminta alat (kosong = otomatis)   // false = buzzer aktif, true = buzzer pasif (sirene)
WiFiManager wm;
Preferences pref;
float riseCm=2, refDist=0;
float bakCm=50;                            // tinggi bak, hanya untuk skala penggaris di tampilan
float emptyCm=63, fullCm=20, resetCm=25, dist=63;
bool otaOk=false;
bool full=false, buzOn=true, sensorErr=false, serverUp=false;
volatile bool waPending=false;
// Isi pesan bot WhatsApp (bisa diganti di Pengaturan, maksimal 600 byte) dan saklar bot
#define WA1_BAWAAN "PERINGATAN! Air bak mandi sudah penuh.\nMatikan alarm: https://bathpintar.web.app"
#define WA2_BAWAAN "PENGINGAT! Air bak mandi masih penuh.\nMatikan alarm: https://bathpintar.web.app"
char wa1[601]=WA1_BAWAAN, wa2[601]=WA2_BAWAAN;
volatile bool waMati=false;
String token, groupId, url, key, apkUrl="https://github.com/BaksoTumpah/SmartBath/releases/latest/download/SmartBath.apk";
float nearCm=25; bool nearSent=false;
int tundaSec=5;                        // air harus bertahan sekian detik sebelum notifikasi dikirim (buzzer tetap langsung)
uint32_t tahanPenuh=0, tahanHampir=0; bool kirimPenuh=false, kirimHampir=false;
volatile uint8_t pend=0;               // bit0 hampir penuh, bit1 penuh, bit2 habis, bit3 sensor
long sleepSecs=0;                       // dikirim ke server sebelum tidur panjang
uint32_t evAt[6]={0};
int sensWhy=0; uint32_t okCount=0, badCount=0;   // diagnosa sensor
struct Ev { uint8_t t; uint32_t ms; };
Ev evlog[20]; int evn=0;
void catat(int bit){ pend|=(1<<bit); evAt[bit]=millis(); evlog[evn%20]={(uint8_t)bit,millis()}; evn++; }   // antrean kirim + riwayat
float avg=0; bool lvlInit=false;        // avg: rata-rata lambat untuk logika jeda dan air habis
int emptyN=0; bool hadWater=false;
bool takWajar=false, sudahLapor=false;  // lapor sensor bermasalah: sekali per gangguan
volatile bool waSensor=false; volatile bool waSensorWajar=false;
volatile bool ackPress=false;
const int V=12;                         // jendela pemungutan suara, sekitar 0,85 detik
float rb[V]; int rbi=0, rbn=0;
uint32_t tSense=0, tOk=0, tWifi=0, tDown=0;

// Alarm tambahan (semua bisa diatur di Pengaturan; 0 = mati)
int ringSec=60, snzMin=2, nearSec=10;   // lama bunyi, jeda snooze, jarak bip "hampir penuh"
float emgCm=1;                          // naik sekian cm di atas batas penuh = darurat
bool emergency=false, snoozed=false, nearMute=false;
int tenangSec=20;                       // alarm dijeda otomatis jika air tidak naik selama ini (0 = mati)
float ovrCm=47;                         // tinggi air di atas ini = overload: tidak pernah dijeda otomatis
bool lebih=false, otomatis=false;
// Jam senyap (jam tidur): alarm bunyi sekali, lalu bip berkala + pengingat tiap ULANG_MS sampai dijeda atau air surut
const uint32_t ULANG_MS=120000, ULANG_WA_MS=600000;   // notifikasi HP 2 menit, WhatsApp 10 menit (hemat kuota)
bool senyap=false; volatile bool waUlang=false;

// Ukur waktu pantulan dengan interupsi: akurat walau Wi-Fi atau tugas lain sedang sibuk
volatile uint32_t eT0=0, eT1=0; volatile bool eRise=false, eDone=false;
void IRAM_ATTR onEcho(){
  if((REG_READ(GPIO_IN_REG)>>ECHO)&1){ eT0=micros(); eRise=true; }
  else if(eRise){ eT1=micros(); eDone=true; }
}
long pingUs(bool &idleHigh){
  idleHigh=digitalRead(ECHO);
  eRise=false; eDone=false;
  digitalWrite(TRIG,LOW); delayMicroseconds(3);
  digitalWrite(TRIG,HIGH); delayMicroseconds(10); digitalWrite(TRIG,LOW);
  uint32_t t=millis();
  while(!eDone && millis()-t<30) delay(1);
  return eDone ? (long)(eT1-eT0) : 0;
}
// Perkiraan ketinggian untuk tampilan: kelompok sampel terbanyak (selisih 2 cm) dari 12 sampel terakhir.
// Gema jauh sesaat (permukaan miring karena gelombang) tidak membentuk mayoritas, jadi angka tidak jatuh ke 0%.
float farV=0; int farN=0;
float cluster(bool &ok){
  int best=0; float bm=0;
  for(int a=0;a<rbn;a++){
    float c=rb[(rbi-1-a+V)%V]; int n=0; float s=0;      // dari yang terbaru: seri dimenangkan sampel terbaru
    for(int j=0;j<rbn;j++) if(fabsf(rb[j]-c)<=2.0f){ n++; s+=rb[j]; }
    if(n>best){ best=n; bm=s/n; }
  }
  int need = rbn>=V ? 6 : (rbn/2>3 ? rbn/2 : 3);
  ok = best>=need;
  return bm;
}
// Selagi alarm bunyi, tinggi air dicatat tiap detik. Tidak naik selama tenangSec (atau turun) = keran sudah ditutup,
// jadi alarm dijeda sendiri. Bunyi lagi jika air naik "rise" cm atau masuk overload.
void jedaOtomatis(float tinggi){
  static float r[61]; static int n=0; static uint32_t t=0; static bool penuhLalu=false;
  bool penuh = usFull && buzOn && !lebih, hampir = !full && nearSent && !nearMute && nearSec>0;
  if(tenangSec<=0 || sensorErr || !(penuh||hampir) || penuh!=penuhLalu){ n=0; penuhLalu=penuh; t=millis(); return; }
  if(millis()-t<1000) return;
  t=millis();
  int w=tenangSec+1;
  if(n>=w){ for(int i=0;i<w-1;i++) r[i]=r[i+1]; n=w-1; }
  r[n++]=tinggi;
  if(n<w) return;
  float awal=(r[0]+r[1]+r[2])/3, akhir=(r[n-1]+r[n-2]+r[n-3])/3;
  if(akhir-awal>=0.3f) return;          // masih naik
  if(penuh){ buzOn=false; refDist=avg; otomatis=true; } else nearMute=true;
  n=0;
}
int bacaPaku(){
  digitalWrite(PAKU_KIRIM,LOW); delayMicroseconds(200);
  int diam=analogRead(PAKU_BACA);                 // gangguan saat tidak diberi daya
  digitalWrite(PAKU_KIRIM,HIGH); delayMicroseconds(200);
  long t=0; for(int i=0;i<4;i++) t+=analogRead(PAKU_BACA);
  digitalWrite(PAKU_KIRIM,LOW);
  return max(0,(int)(t/4)-diam);
}
// full = ultrasonik ATAU sensor paku. Awal dan akhir kondisi penuh diurus di sini.
void gabungPenuh(){
  bool f=usFull||pakuFull;
  if(f && !full){ full=true; kirimPenuh=false; buzOn=true; pend&=~1; wsForce=true; }
  else if(!f && full){ full=false; waPending=false; pend&=~2; buzOn=true; emergency=false; lebih=false; otomatis=false; wsForce=true; }
}
// Dibaca tiap 200 ms. Penuh setelah terendam 1 detik terus-menerus, lepas setelah kering 5 detik
// (agar riak di ujung paku tidak membuat alarm dan WhatsApp berulang).
void cekPaku(){
  static uint32_t t=0; static int basah=0, kering=0;
  if(!pakuOn){ basah=kering=0; if(pakuFull){ pakuFull=false; gabungPenuh(); } return; }
  uint32_t now=millis();
  if(now-t<200) return;
  t=now;
  pakuNilai=bacaPaku();
  if(pakuNilai>=pakuAmbang){ kering=0; if(basah<5) basah++; }
  else{ basah=0; if(kering<25) kering++; }
  if(!pakuFull && basah>=5){
    pakuFull=true; pakuSejak=now; pakuSudahJeda=false;
    if(sensorErr) buzOn=true;               // data ultrasonik basi: tetap bunyikan
    gabungPenuh();
  } else if(pakuFull && kering>=25){ pakuFull=false; gabungPenuh(); }
  if(!pakuFull) return;
  if(!kirimPenuh && now-pakuSejak>=tundaSec*1000UL){ kirimPenuh=true; waUlang=false; waPending=true; catat(1); }
  // Hanya sensor paku yang membaca penuh: tidak ada data tinggi air, jadi alarm dijeda
  // sesuai "Jeda otomatis" (0 = tidak dijeda). Sekali saja per kejadian.
  if((!usFull || sensorErr) && buzOn && !pakuSudahJeda && tenangSec>0 && now-pakuSejak>=tenangSec*1000UL){ buzOn=false; refDist=avg; otomatis=true; pakuSudahJeda=true; wsForce=true; }
}
void readSensor(){
  bool ih; long us=pingUs(ih);
  if(us==0){ delay(40); us=pingUs(ih); }        // coba sekali lagi
  float d=us*0.01715f;
  // Lebih jauh dari dasar bak = mustahil: pantulan nyasar (memantul ke dinding karena gelombang), dibuang.
  if(d<2 || d>400 || d>emptyCm+8){
    sensWhy = ih ? 1 : (us==0 ? 2 : 3); badCount++;
    sensorErr=millis()-tOk>3000;
    return;
  }
  okCount++; sensWhy=0;
  tOk=millis(); sensorErr=false;
  rb[rbi]=d; rbi=(rbi+1)%V; if(rbn<V) rbn++;
  // Tampilan: kelompok sampel terbanyak. Mendekat diterima cepat; tiba-tiba menjauh (>6 cm) harus bertahan 1,5 detik.
  bool cok; float est=cluster(cok);
  if(!lvlInit){ if(cok){ dist=est; avg=est; lvlInit=true; } }
  else if(cok){
    if(est>dist+6){
      if(farN==0 || fabsf(est-farV)>3){ farV=est; farN=1; } else farN++;
      if(farN>=21){ dist=est; farN=0; }
    } else { farN=0; dist+=0.5f*(est-dist); }
    avg+=0.08f*(dist-avg);
  }
  if(rbn<V) return;
  // Alarm: pemungutan suara 12 sampel terakhir. Kebal gelombang dan lonjakan sesaat, bereaksi <1 detik.
  int below=0, above=0, nb=0, na=0;
  for(int i=0;i<V;i++){
    if(rb[i]<=fullCm) below++;
    if(rb[i]>=resetCm) above++;
    if(rb[i]<=nearCm) nb++;
    if(rb[i]>=nearCm+3) na++;
  }
  if(!usFull){ if(below>=7){ usFull=true; if(full && !buzOn && otomatis) buzOn=true; gabungPenuh(); } }   // ultrasonik menyusul setelah jeda otomatis paku: bunyi lagi
  else if(above>=10){ usFull=false; gabungPenuh(); }
  if(!nearSent){ if(nb>=7){ nearSent=true; kirimHampir=false; } }
  else if(na>=10){ nearSent=false; pend&=~1; }
  // Konfirmasi: benda yang lewat sebentar membunyikan buzzer, tetapi tidak mengirim notifikasi HP atau WhatsApp.
  // Hitungan jalan selama mayoritas sampel masih di batas; gelombang (sebagian sampel lepas) tidak mengulang hitungan.
  if(below>=7){ if(!tahanPenuh) tahanPenuh=millis(); } else if(below<=2) tahanPenuh=0;
  if(nb>=7){ if(!tahanHampir) tahanHampir=millis(); } else if(nb<=2) tahanHampir=0;
  if(full && !kirimPenuh && tahanPenuh && millis()-tahanPenuh>=tundaSec*1000UL){ kirimPenuh=true; waUlang=false; waPending=true; catat(1); }
  if(nearSent && !kirimHampir && tahanHampir && millis()-tahanHampir>=tundaSec*1000UL){ kirimHampir=true; if(!full) catat(0); }
  // Air habis: pernah ada air lebih dari 12 cm, lalu tinggi 3 cm atau kurang selama 10 detik
  float hgt=emptyCm-avg;
  if(hgt>12){ hadWater=true; emptyN=0; }
  else if(hadWater && hgt<=3){ if(++emptyN>=140){ catat(2); hadWater=false; emptyN=0; } }
  else emptyN=0;
  // Darurat: air terus naik melewati batas penuh. Membatalkan jeda dan snooze sekali saat mulai.
  if(full && emgCm>0 && avg<=fullCm-emgCm){ if(!emergency){ emergency=true; buzOn=true; } }
  else if(!full || emgCm<=0 || avg>fullCm-emgCm+0.5f) emergency=false;
  // Overload: di atas batas ini alarm dihidupkan lagi, tanpa snooze, dan hanya bisa dijeda manual
  float tinggi=emptyCm-avg;
  float ovr=max(ovrCm,emptyCm-fullCm+0.5f);    // batas overload selalu di atas batas penuh
  if(full && tinggi>ovr){ if(!lebih){ lebih=true; buzOn=true; } }
  else if(!full || tinggi<=ovr-0.5f) lebih=false;
  jedaOtomatis(tinggi);
  if(!nearSent) nearMute=false;
  if(!full) buzOn=true;                  // air sudah turun: siaga lagi
  else if(!buzOn && usFull){    // tanpa data ultrasonik penuh, jarak tidak dipakai untuk bunyi lagi
    if(avg>refDist) refDist=avg;          // ikuti titik air terendah
    else if(refDist-avg>=riseCm) buzOn=true;   // naik lagi: bunyi
  }
}

// Lapor sensor bermasalah. Pembacaan diulang terus; baru dilaporkan jika tetap bermasalah dalam 3 putaran (30 detik).
// Bermasalah: tidak ada pantulan, atau air terbaca lebih tinggi dari bak (mustahil: ada benda di bawah sensor).
// Setelah lapor berhenti. Siap melapor lagi kalau pembacaan sudah normal 60 detik. Alarm air tidak diubah.
const uint32_t PUTARAN_MS=10000; const int PUTARAN=3;
void cekSensor(){
  static uint32_t awal=0, baik=0;
  uint32_t now=millis(); if(!now) now=1;
  float batas=max(bakCm,emptyCm-fullCm)+5, tinggi=emptyCm-avg;
  if(!lvlInit) takWajar=false;
  else if(tinggi>batas) takWajar=true;
  else if(tinggi<batas-1) takWajar=false;
  if(sensorErr || takWajar){
    baik=0; if(!awal) awal=now;
    if(!sudahLapor && now-awal>=PUTARAN*PUTARAN_MS){
      sudahLapor=true; catat(3); waSensorWajar=!sensorErr; waSensor=true;
    }
  } else {
    if(!baik) baik=now;
    if(now-baik>=(sudahLapor?60000UL:PUTARAN_MS)){ awal=0; if(sudahLapor){ sudahLapor=false; pend&=~8; } waSensor=false; }
  }
}

// Penanda "sedang mengisi" dari naiknya tinggi air (tanpa sensor tambahan). Dicatat tiap 5 detik, jendela 30 detik.
// Mulai: naik >= 0,8 cm dan naik di sedikitnya 4 dari 6 selang (lonjakan sekali, mis. orang masuk bak, diabaikan).
// Berhenti: 15 detik terakhir naik kurang dari 0,2 cm.
bool filling=false;
void cekIsi(){
  static float r[7]; static int n=0; static uint32_t t=0;
  if(millis()-t<5000) return;
  t=millis();
  if(!lvlInit || sensorErr){ n=0; filling=false; return; }
  if(n==7){ for(int i=0;i<6;i++) r[i]=r[i+1]; n=6; }
  r[n++]=emptyCm-avg;
  if(n<7) return;
  int up=0; for(int i=1;i<7;i++) if(r[i]-r[i-1]>0.05f) up++;
  if(!filling) filling = up>=4 && r[6]-r[0]>=0.8f;
  else if(r[6]-r[3]<0.2f) filling=false;
}

// Task terpisah agar pengiriman WA tidak menahan alarm dan tombol
// ---- Koneksi realtime ke server (WebSocket): status keluar, perintah dan konfirmasi masuk
WebSocketsClient ws;
volatile bool wsUp=false; volatile bool wsForce=false;
volatile int viewers=0;                  // jumlah penonton online (dari server)
String cmdJauh, balasan; volatile bool adaJauh=false, adaBalasan=false;   // permintaan halaman online
uint32_t evSent[6]={0}; uint8_t evTries[6]={0};
static const char* EVN[]={"near","full","empty","sensor","test","remind"};
String wsHdr;

void onWs(WStype_t t, uint8_t* p, size_t n){
  if(t==WStype_CONNECTED){ wsUp=true; ws.sendTXT("{\"hi\":1}"); }
  else if(t==WStype_DISCONNECTED){ wsUp=false; viewers=0; }
  else if(t==WStype_TEXT){
    String s((const char*)p,n);
    if(s.startsWith("set:") || s.startsWith("groups:") || s.startsWith("daya:") || s=="{\"c\":\"cfg\"}" || s=="{\"c\":\"diag\"}"){
      if(!adaJauh && !adaBalasan){ cmdJauh=s.startsWith("{")?(s.indexOf("cfg")>0?"cfg":"diag"):s; adaJauh=true; }
      return;
    }
    if(s.indexOf("\"c\":\"pause\"")>=0) remotePause=true;
    if(s.indexOf("\"c\":\"ring\"")>=0) remoteRing=true;
    if(s.indexOf("\"c\":\"update\"")>=0) remoteUpdate=true;
    int i=s.indexOf("\"v\":"); if(i>=0) viewers=s.substring(i+4).toInt();
    i=s.indexOf("\"ack\":\"");
    if(i>=0){
      String e=s.substring(i+7,s.indexOf('"',i+7));
      for(int k=0;k<6;k++) if(e==EVN[k]){ pend&=~(1<<k); evTries[k]=0; }
    }
  }
}

void wsTask(void*){
  bool started=false; uint32_t lastSend=0; float lastD=-999;
  for(;;){
    if(!started && WiFi.status()==WL_CONNECTED && url.length() && key.length()){
      String host=url; host.replace("https://",""); host.replace("http://","");
      int sl=host.indexOf('/'); if(sl>0) host=host.substring(0,sl);
      wsHdr="X-Key: "+key; ws.setExtraHeaders(wsHdr.c_str());
      ws.beginSSL(host,443,String("/ws?role=dev"),String(""),String(""));
      ws.onEvent(onWs); ws.setReconnectInterval(5000); ws.enableHeartbeat(20000,8000,2);
      started=true;
    }
    if(started){
      ws.loop();
      if(wsUp){
        uint32_t now=millis();
        if(adaBalasan){ ws.sendTXT(balasan); balasan=""; adaBalasan=false; }
        uint32_t gap = viewers>0 ? 500 : (full ? 3000 : 10000);    // dipantau: tiap 0,5 detik
        if(wsForce || now-lastSend>=gap || (viewers>0 && fabs(dist-lastD)>=0.2 && now-lastSend>=200)){
          char j[660];
          snprintf(j,sizeof j,"{\"s\":{\"ml\":%d,\"fw\":\"%s\",\"us\":%d,\"up\":%d,\"mr\":%d,\"sr\":%d,\"bp\":%d,\"rs\":%d,\"em\":%d,\"sz\":%d,\"isi\":%d,\"d\":%.1f,\"e\":%.0f,\"f\":%.0f,\"full\":%d,\"on\":%d,\"err\":%d,\"sw\":%d,\"tw\":%d,\"t\":%.1f,\"ip\":\"%s\",\"sl\":%ld,\"n\":%.0f,\"lb\":%d,\"ao\":%d,\"bs\":%d,\"off\":%d,\"bk\":%.0f,\"wm\":%d,\"pf\":%d}}",
            senyap,FW_VERSION,upState,upPct,manualRing,snzLeft,beepNear,(int)WiFi.RSSI(),emergency,snoozed,filling,dist,emptyCm,fullCm,full,buzOn,sensorErr,sensWhy,takWajar,chipT(),WiFi.localIP().toString().c_str(),sleepSecs,nearCm,lebih,otomatis,bisu,mintaMati>0,bakCm,waMati,pakuFull);
          if(ws.sendTXT(j)){ lastSend=now; lastD=dist; wsForce=false; }
        }
        if(ackPress && ws.sendTXT("{\"r\":1}")) ackPress=false;      // beri tahu penonton: perintah diterima
        // peristiwa: ulangi tiap 20 detik sampai dikonfirmasi, menyerah setelah 3 kali atau 10 menit
        static const int order[]={1,0,2,3,4,5};
        for(int a=0;a<6;a++){
          int k=order[a];
          if(!(pend&(1<<k))) continue;
          if(evTries[k]>=3 || now-evAt[k]>600000UL){ pend&=~(1<<k); evTries[k]=0; continue; }
          if(evTries[k]==0 || now-evSent[k]>=20000){
            String m="{\"ev\":\""+String(EVN[k])+"\"}";
            if(ws.sendTXT(m)){ evSent[k]=now; evTries[k]++; }
            break;
          }
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

String kodeUrl(const char* t){
  static const char H[]="0123456789ABCDEF"; String o; o.reserve(strlen(t)*3);
  for(;*t;t++){ uint8_t c=*t;
    if(isalnum(c)||c=='-'||c=='_'||c=='.') o+=(char)c; else { o+='%'; o+=H[c>>4]; o+=H[c&15]; } }
  return o;
}
void waTask(void*){
  for(;;){
    static uint32_t lw=0;
    if(waMati) waPending=waSensor=false; // bot dimatikan: jangan simpan pesan untuk dikirim belakangan
    if((waPending || waSensor) && millis()-lw>2000 && WiFi.status()==WL_CONNECTED && token.length() && groupId.length()){ lw=millis();
      bool air=waPending;                  // pesan air didahulukan
      const char* pesan = air ? (waUlang?wa2:wa1)
        : waSensorWajar ? "PERHATIAN! Sensor SmartBath membaca tinggi air tidak wajar (melebihi tinggi bak). Cek benda di bawah sensor dan awasi bak langsung.\nhttps://bathpintar.web.app"
        : "PERHATIAN! Sensor SmartBath tidak terbaca. Alarm air mungkin tidak akurat, awasi bak langsung.\nhttps://bathpintar.web.app";
      WiFiClientSecure c; c.setInsecure();
      HTTPClient h;
      if(h.begin(c,"https://api.fonnte.com/send")){
        h.addHeader("Authorization",token);
        h.addHeader("Content-Type","application/x-www-form-urlencoded");
        int code=h.POST("target="+kodeUrl(groupId.c_str())+"&message="+kodeUrl(pesan));
        // Hanya sekali per kejadian, agar tidak spam
        if(code>0){ if(air) waPending=false; else waSensor=false; }
        h.end();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

String fonnte(const char* path){
  WiFiClientSecure c; c.setInsecure();
  HTTPClient h; String out="{\"detail\":\"tidak tersambung\"}";
  if(h.begin(c,String("https://api.fonnte.com/")+path)){
    h.addHeader("Authorization",token);
    if(h.POST("")>0) out=h.getString();
    h.end();
  }
  return out;
}

// ---- Update firmware sekali tekan: ambil dari rilis terbaru di GitHub
#define RILIS "https://github.com/BaksoTumpah/SmartBath/releases/latest/download/"
// GitHub mengalihkan unduhan ke server lain: ambil alamat akhirnya dulu, baru unduh
String tujuan(const String& u){
  WiFiClientSecure c; c.setCACert(ROOT_CA); HTTPClient h; String out="";
  const char* k[]={"Location"};
  String kini=u;
  for(int i=0;i<4;i++){
    if(!h.begin(c,kini)) break;
    h.collectHeaders(k,1);
    int code=h.GET();
    String ke=h.header("Location");
    h.end(); c.stop();
    if(code==200){ out=kini; break; }
    if((code!=301 && code!=302 && code!=307) || !ke.startsWith("https://")) break;
    kini=ke;
  }
  return out;
}
int versi(const String& v){ int i=v.indexOf('.'); return v.toInt()*1000+(i>0?v.substring(i+1).toInt():0); }
int jalankanUpdate(){
  String u=tujuan(RILIS "version.txt"), baru="";
  if(u.length()){
    WiFiClientSecure c; c.setCACert(ROOT_CA); HTTPClient h;
    if(h.begin(c,u)){ if(h.GET()==200){ baru=h.getString(); baru.trim(); } h.end(); }
  }
  if(!baru.length() || baru.length()>11) return 5;
  if(versi(baru)<=versi(FW_VERSION)) return 4;
  if(full || manualRing) return 6;
  String bin=tujuan(RILIS "firmware-ota.bin");
  if(!bin.length()) return 5;
  WiFiClientSecure c; c.setCACert(ROOT_CA);
  upState=2; upPct=0; wsForce=true;
  httpUpdate.rebootOnUpdate(false);
  httpUpdate.onProgress([](int n,int total){ if(total>0) upPct=n*100LL/total; });
  return httpUpdate.update(c,bin)==HTTP_UPDATE_OK ? 3 : 5;
}
void upTask(void*){
  int hasil=jalankanUpdate();          // objek sambungan sudah dibebaskan saat fungsi selesai
  upState=hasil; wsForce=true;
  if(hasil==3){ vTaskDelay(pdMS_TO_TICKS(2500)); ESP.restart(); }
  vTaskDelete(NULL);
}
void mulaiUpdate(){
  if(upState==1 || upState==2 || upState==3 || Update.isRunning()) return;
  if(full || manualRing){ upState=6; wsForce=true; return; }
  upState=1; upPct=0; wsForce=true;
  if(xTaskCreate(upTask,"up",12288,NULL,1,NULL)!=pdPASS) upState=5;
}

// ---- Pulih otomatis: Wi-Fi putus lama -> restart, dengan jeda bertahap agar tidak restart terus-menerus
void cekWifi(bool up){
  static uint32_t putus=0, sambung=0;
  uint32_t now=millis();
  if(up){
    putus=0;
    if(!sambung) sambung=now;
    else if(now-sambung>60000){ if(pref.getInt("rc",0)) pref.putInt("rc",0); sambung=now; }   // stabil: hitungan jeda diulang
    return;
  }
  sambung=0;
  // tidak restart saat: belum pernah diatur, portal pengaturan terbuka, alarm bunyi, atau sedang update
  if(!wm.getWiFiIsSaved() || wm.getConfigPortalActive() || full || manualRing || Update.isRunning() || upState==2){ putus=0; return; }
  if(!putus){ putus=now; return; }
  static const int JEDA[]={5,10,20,30};            // menit
  int n=constrain(pref.getInt("rc",0),0,3);
  if(now-putus >= JEDA[n]*60000UL){ pref.putInt("rc",n<3?n+1:3); delay(100); ESP.restart(); }
}

bool schOn=false;
int holdSec=5;
int chkMin=3; float deltaCm=2;
// Bertahan selama deep sleep
RTC_DATA_ATTR bool woke=false, moving=false;
RTC_DATA_ATTR time_t manualEnd=0;
RTC_DATA_ATTR float lastD=0;
RTC_DATA_ATTR int calm=0;
int s1=1320, s2=300, tz=7, manMin=60;     // menit sejak 00:00
uint32_t chirp=0;

// Jam dari internet (NTP). Jika jam belum didapat, alat tetap siaga.
bool inWindow(){
  struct tm t; if(!schOn || !getLocalTime(&t,0)) return false;
  int m=t.tm_hour*60+t.tm_min;
  return s1<s2 ? (m>=s1 && m<s2) : (s1>s2 && (m>=s1 || m<s2));
}
bool asleep(){
  if(manualEnd && time(nullptr)>=manualEnd) manualEnd=0;
  bool w=inWindow(); if(!w) woke=false;
  return manualEnd || (w && !woke);
}
void press(){
  if(manualRing){ manualRing=false; wsForce=true; if(!(full && buzOn)) return; }   // tombol jeda juga mematikan bunyi manual
  if(full && buzOn){ buzOn=false; refDist=avg; }
  else if(asleep() && !full){ manualEnd=0; woke=inWindow(); chirp=millis(); }
  else{ if(nearSent && !full) nearMute=true; chirp=millis(); }   // bip pendek; sekaligus jeda bip hampir penuh
}
void toggleRing(){ manualRing=!manualRing; manualT0=millis(); wsForce=true; }
void setClock(){ configTime(tz*3600,0,"pool.ntp.org"); }
int toMin(const String& v){ return v.substring(0,2).toInt()*60+v.substring(3,5).toInt(); }

void matiTotal(){
  digitalWrite(BUZ,LOW); digitalWrite(LED,LOW);
  tungguLepas();
  if(!ditekan()) esp_deep_sleep_enable_gpio_wakeup(1ULL<<BTN,sentuh?ESP_GPIO_WAKEUP_GPIO_HIGH:ESP_GPIO_WAKEUP_GPIO_LOW);
  else esp_sleep_enable_timer_wakeup(30*1000000ULL);   // sensor basah: cek lagi 30 detik, jangan sampai tidak bisa dibangunkan
  esp_deep_sleep_start();
}
// aksi: "mati" (daya), "bisu" (buzzer saja), "bunyi" (buzzer hidup lagi), "wamati"/"wahidup" (bot WhatsApp)
extern volatile bool wsForce;
const char* pesanDaya(const String& a){
  return a=="mati"?"Alat dimatikan.":a=="bisu"?"Buzzer dimatikan.":a=="wamati"?"Bot WhatsApp dimatikan.":a=="wahidup"?"Bot WhatsApp dihidupkan.":"Buzzer dihidupkan.";
}
bool aksiDaya(const String& a){
  if(a=="mati") mintaMati=millis()|1;
  else if(a=="bisu" || a=="bunyi"){ bisu=a=="bisu"; pref.putBool("bs",bisu); }
  else if(a=="wamati" || a=="wahidup"){ waMati=a=="wamati"; pref.putBool("wm",waMati); if(waMati) waPending=waSensor=false; }
  else return false;
  wsForce=true; return true;
}
void button(){
  static bool raw=false, st=false, held=false; static uint32_t tc=0, td=0, tb=0;
  bool r=ditekan();
  if(r!=raw){ raw=r; tc=millis(); }
  if(millis()-tc>(sentuh?80UL:40UL) && r!=st){
    st=r;
    if(st){ td=millis(); held=false;
      // sensor sentuh: jeda alarm langsung saat disentuh. Hanya sentuhan BARU, air yang sudah menempel tidak menjeda
      if(sentuh && ((full && buzOn) || manualRing)){ press(); held=true; }
    }
    else if(!held){
      uint32_t lama=millis()-td;
      if(sentuh && lama>20000){}                                    // terlalu lama: kemungkinan air menempel, abaikan
      else if(lama>=holdSec*1000UL){ manualEnd=time(nullptr)+manMin*60; chirp=millis(); }  // tahan sesuai pengaturan
      else press();
    }
  }
  // hapus PIN dan Wi-Fi: tombol tekan ditahan 10 detik, atau tombol BOOT (sensor sentuh tidak bisa, agar air tidak menghapus)
  if(digitalRead(BOOTBTN)==HIGH) tb=0; else if(!tb) tb=millis();
  if((!sentuh && st && !held && millis()-td>10000) || (tb && millis()-tb>10000)){ held=true; pref.remove("pin"); wm.resetSettings(); ESP.restart(); }
}

float measure(){
  float s[9]; int k=0;
  for(int i=0;i<9;i++){
    bool ih; float d=pingUs(ih)*0.01715f;
    if(d>=2 && d<=400) s[k++]=d;
    delay(60);
  }
  if(k<3) return -1;
  std::sort(s,s+k); return s[k/2];
}
void goSleep(bool announce=false){
  if(passive) ledcWriteTone(0,0); else digitalWrite(BUZ,LOW);
  digitalWrite(LED,LOW);
  uint32_t sec=moving?30:chkMin*60; long total=0;       // air berubah: cek lebih rapat
  if(manualEnd){ total=manualEnd-time(nullptr); sec=min<uint32_t>(sec,max<long>(1,total)); }
  else { struct tm t; if(getLocalTime(&t,0)){
    int left=((s2-(t.tm_hour*60+t.tm_min)+1440)%1440)*60-t.tm_sec;
    if(left>0){ total=left; sec=min<uint32_t>(sec,left); } } }
  if(announce && total>0 && wsUp){ sleepSecs=total; wsForce=true; for(int i=0;i<40 && wsForce;i++) delay(50); delay(300); }  // beri tahu server: tidur sengaja
  tungguLepas();
  esp_sleep_enable_timer_wakeup(sec*1000000ULL);
  if(!ditekan()) esp_deep_sleep_enable_gpio_wakeup(1ULL<<BTN,sentuh?ESP_GPIO_WAKEUP_GPIO_HIGH:ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

String teksWa(const char* t){ String o=t; o.replace("\\","\\\\"); o.replace("\"","\\\""); o.replace("\n","\\n"); return "\""+o+"\""; }
// Rapikan isi pesan dari pengaturan: buang karakter kendali, potong di batas huruf UTF-8, kosong = pesan bawaan
void setelWa(char* tujuan,const String& t,const char* bawaan){
  String o; o.reserve(t.length());
  for(unsigned i=0;i<t.length();i++){ char c=t[i]; if(c=='\r') continue; o+=((uint8_t)c<32 && c!='\n')?' ':c; }
  o.trim();
  unsigned n=o.length();
  if(n>600){ n=600; while(n>0 && (o[n]&0xC0)==0x80) n--; }
  if(!n){ strlcpy(tujuan,bawaan,601); return; }
  memcpy(tujuan,o.c_str(),n); tujuan[n]=0;
}
String cfgJson(){
  String g=groupId; g.replace("\"","");
  char j[800];
  snprintf(j,sizeof j,"{\"empty\":%.0f,\"full\":%.0f,\"reset\":%.0f,\"rise\":%.0f,\"group\":\"%.60s\","
    "\"sch\":%d,\"s1\":\"%02d:%02d\",\"s2\":\"%02d:%02d\",\"tz\":%d,\"man\":%d,\"chk\":%d,\"dlt\":%.0f,\"hold\":%d,\"near\":%.0f,\"url\":\"%.100s\",\"apk\":\"%.110s\",\"bz\":%d,\"sip\":\"%.15s\",\"ring\":%d,\"snz\":%d,\"nsec\":%d,\"emg\":%.1f,\"tnd\":%d,\"tng\":%d,\"ovr\":%.1f,\"bak\":%.0f,\"pk\":%d,\"amb\":%d}",
    emptyCm,fullCm,resetCm,riseCm,g.c_str(),schOn,s1/60,s1%60,s2/60,s2%60,tz,manMin,chkMin,deltaCm,holdSec,nearCm,url.c_str(),apkUrl.c_str(),passive,sip.c_str(),ringSec,snzMin,nearSec,emgCm,tundaSec,tenangSec,ovrCm,bakCm,pakuOn,pakuAmbang);
  String o=j; o.remove(o.length()-1);
  return o+",\"wa1\":"+teksWa(wa1)+",\"wa2\":"+teksWa(wa2)+"}";
}
String diagJson(){
  bool ih; long us=pingUs(ih); char j[220];
  int pv=bacaPaku();
  snprintf(j,sizeof j,"{\"pv\":%d,\"pon\":%d,\"pf\":%d,\"amb\":%d,\"idle\":%d,\"us\":%ld,\"cm\":%.1f,\"ok\":%lu,\"bad\":%lu,\"why\":%d}",pv,pakuOn,pakuFull,pakuAmbang,ih,us,us*0.01715f,(unsigned long)okCount,(unsigned long)badCount,sensWhy);
  return j;
}
template<class A,class B> String simpanCfg(A arg,B ada,bool jauh,int& kode,bool& restart){
  kode=200; restart=false;
    if(arg("pin")!=pinCode){ kode=403; return "PIN salah."; }
    float e=arg("empty").toFloat(), f=arg("full").toFloat(), r=arg("reset").toFloat();
    if(f<3 || r<=f || e<=r || e>400){ kode=400; return "Urutan harus: penuh < reset < kosong."; }
    String nsip=jauh?sip:arg("sip"); nsip.trim();
    { IPAddress t; if(nsip.length() && !t.fromString(nsip)){ kode=400; return "IP tetap tidak valid. Contoh: 192.168.1.100"; } }
    emptyCm=e; fullCm=f; resetCm=r;
    pref.putFloat("e",e); pref.putFloat("f",f); pref.putFloat("r",r);
    float up=arg("rise").toFloat();
    if(up>=1 && up<=20){ riseCm=up; pref.putFloat("up",up); }
    if(arg("token").length()){ token=arg("token"); pref.putString("tk",token); }
    bool needRestart=false, nb=arg("bz")=="1";
    if(nb!=passive){ pref.putBool("bz",nb); needRestart=true; }
    if(nsip!=sip){ sip=nsip; pref.putString("sip",sip); needRestart=true; }
    String np=arg("newpin");
    if(np.length()>=4 && np.length()<=8){ pinCode=np; pref.putString("pin",np); }
    if(!jauh){
      String oldUrl=url, oldKey=key;
      url=arg("url"); if(url.endsWith("/")) url.remove(url.length()-1); url.replace("\"",""); pref.putString("url",url);
      if(arg("key").length()){ key=arg("key"); pref.putString("key",key); }
      if(url!=oldUrl || key!=oldKey) needRestart=true;
    }
    if(ada("ring")){        // halaman lama tidak mengirim isian ini
      ringSec=constrain(arg("ring").toInt(),10,600); snzMin=constrain(arg("snz").toInt(),0,30);
      nearSec=constrain(arg("nsec").toInt(),0,120); emgCm=constrain(arg("emg").toFloat(),0.0f,10.0f);
      pref.putInt("rg",ringSec); pref.putInt("sz",snzMin); pref.putInt("ns",nearSec); pref.putFloat("em",emgCm);
    }
    if(ada("tng")){ int v=arg("tng").toInt(); tenangSec=v<=0?0:constrain(v,5,60); pref.putInt("tg",tenangSec); }
    if(ada("wa1")){ setelWa(wa1,arg("wa1"),WA1_BAWAAN); pref.putString("w1",wa1); }
    if(ada("wa2")){ setelWa(wa2,arg("wa2"),WA2_BAWAAN); pref.putString("w2",wa2); }
    if(ada("amb")){        // halaman lama tidak mengirim isian ini
      pakuOn=ada("pk"); pakuAmbang=constrain(arg("amb").toInt(),50,4000);
      pref.putBool("pk",pakuOn); pref.putInt("amb",pakuAmbang);
    }
    if(ada("bak")){ float v=arg("bak").toFloat(); if(v>=10 && v<=200){ bakCm=v; pref.putFloat("bk",v); } }
    if(ada("ovr")){ float v=arg("ovr").toFloat(); if(v>emptyCm-fullCm && v<emptyCm){ ovrCm=v; pref.putFloat("ov",v); } }
    if(ada("tnd")){ tundaSec=constrain(arg("tnd").toInt(),0,60); pref.putInt("td",tundaSec); }
    float nr=arg("near").toFloat(); if(nr>0){ nearCm=nr; pref.putFloat("nr",nr); }
    apkUrl=arg("apk"); apkUrl.replace("\"",""); pref.putString("apk",apkUrl);
    groupId=arg("group"); pref.putString("gr",groupId);
    schOn=ada("sch"); s1=toMin(arg("s1")); s2=toMin(arg("s2"));
    tz=constrain(arg("tz").toInt(),7,9); manMin=constrain(arg("man").toInt(),1,1440);
    pref.putBool("sc",schOn); pref.putInt("s1",s1); pref.putInt("s2",s2); pref.putInt("tz",tz); pref.putInt("mn",manMin);
    chkMin=constrain(arg("chk").toInt(),1,10); deltaCm=constrain(arg("dlt").toFloat(),1.0f,10.0f);
    holdSec=constrain(arg("hold").toInt(),2,9); pref.putInt("hd",holdSec);
    pref.putInt("ck",chkMin); pref.putFloat("dl",deltaCm);
    woke=false; setClock();
    restart=needRestart;
    return needRestart?"Tersimpan. Alat restart sebentar.":"Tersimpan.";
}
// ---- Permintaan dari halaman online (pengaturan, diagnosa, grup). Dikerjakan di loop utama, dikirim balik oleh wsTask
String paramForm(const String& b,const char* nama,bool* ada=nullptr){
  String k=String(nama)+"="; int i=0;
  while(i<(int)b.length()){
    int j=b.indexOf('&',i); if(j<0) j=b.length();
    if(b.substring(i,j).startsWith(k)){
      String v=b.substring(i+k.length(),j), o=""; v.replace("+"," ");
      for(int p=0;p<(int)v.length();p++){
        if(v[p]=='%' && p+2<(int)v.length()){ char h[3]={v[p+1],v[p+2],0}; o+=(char)strtol(h,NULL,16); p+=2; }
        else o+=v[p];
      }
      if(ada) *ada=true;
      return o;
    }
    i=j+1;
  }
  if(ada) *ada=false;
  return "";
}
String teksJson(const String& t){ String o=t; o.replace("\\","\\\\"); o.replace("\"","\\\""); o.replace("\n"," "); o.replace("\r",""); return "\""+o+"\""; }
void prosesJauh(){
  if(!adaJauh) return;
  String c=cmdJauh; bool restart=false;
  if(c=="cfg") balasan="{\"cfg\":"+cfgJson()+"}";
  else if(c=="diag") balasan="{\"diag\":"+diagJson()+"}";
  else{
    bool set=c.startsWith("set:"), daya=c.startsWith("daya:"); String b=c.substring(c.indexOf(':')+1), m; int kode=403;
    // PIN salah 5 kali dari jauh: dikunci 10 menit agar tidak bisa ditebak
    static uint8_t salah=0; static uint32_t kunci=0;
    if(salah>=5 && millis()-kunci<600000UL) m="Terlalu banyak PIN salah. Coba lagi 10 menit lagi.";
    else{
      if(salah>=5) salah=0;
      String a=daya?paramForm(b,"a"):String();
      if(a=="bunyi" || a=="wahidup"){ aksiDaya(a); m=pesanDaya(a); kode=200; }
      else if(paramForm(b,"pin")!=pinCode){ m="PIN salah."; if(++salah>=5) kunci=millis(); }
      else{
        salah=0;
        if(set) m=simpanCfg([&](const char* n){ return paramForm(b,n); },[&](const char* n){ bool a; paramForm(b,n,&a); return a; },true,kode,restart);
        else if(daya){ if(aksiDaya(a)){ kode=200; m=pesanDaya(a); } else m="Perintah tidak dikenal."; }
        else if(full || !token.length()) m="Simpan token dulu, dan coba saat bak tidak penuh.";
        else{ fonnte("fetch-group"); m=fonnte("get-whatsapp-group"); kode=200; }
      }
    }
    balasan=String(set?"{\"set\":":daya?"{\"daya\":":"{\"groups\":")+"{\"ok\":"+(kode==200?"1":"0")+",\"msg\":"+teksJson(m)+"}}";
  }
  adaJauh=false; adaBalasan=true;
  if(restart){ for(int i=0;i<100 && adaBalasan;i++) delay(20); delay(300); ESP.restart(); }
}

void routes(){
  server.on("/",[]{ server.send_P(200,"text/html",PAGE); });
  server.on("/api/status",[]{
    float h=max(0.0f,emptyCm-dist), p=h/(emptyCm-fullCm)*100;   // bisa lebih dari 100 = overload
    char j[1024];
    snprintf(j,sizeof j,"{\"pf\":%d,\"bs\":%d,\"off\":%d,\"lb\":%d,\"ao\":%d,\"ml\":%d,\"fw\":\"%s\",\"us\":%d,\"up\":%d,\"mr\":%d,\"sr\":%d,\"bp\":%d,\"rs\":%d,\"em\":%d,\"sz\":%d,\"isi\":%d,\"d\":%.1f,\"t\":%.1f,\"h\":%.1f,\"p\":%.1f,\"full\":%d,\"on\":%d,\"err\":%d,\"sw\":%d,\"tw\":%d,\"zz\":%d,"
      "\"wm\":%d,\"cfg\":",
      pakuFull,bisu,mintaMati>0,lebih,otomatis,senyap,FW_VERSION,upState,upPct,manualRing,snzLeft,beepNear,(int)WiFi.RSSI(),emergency,snoozed,filling,dist,chipT(),h,p,full,buzOn,sensorErr,sensWhy,takWajar,asleep()&&!full,waMati);
    server.send(200,"application/json",String(j)+cfgJson()+"}");
  });
  server.on("/api/diag",[]{ server.send(200,"application/json",diagJson()); });
  server.on("/api/events",[]{
    static const char* N[]={"near","full","empty","sensor","test","remind"};
    String o="[";
    for(int i=0;i<min(evn,20);i++){
      Ev&e=evlog[(evn-1-i)%20];
      if(i) o+=",";
      o+="{\"t\":\""+String(N[e.t])+"\",\"ago\":"+String((millis()-e.ms)/1000)+"}";
    }
    server.send(200,"application/json",o+"]");
  });
  server.on("/api/test",HTTP_POST,[]{ catat(4); server.send(200,"text/plain","OK"); });
  server.on("/api/daya",HTTP_POST,[]{
    String a=server.arg("a");
    if(a!="bunyi" && a!="wahidup" && server.arg("pin")!=pinCode){ server.send(403,"text/plain","PIN salah."); return; }
    if(!aksiDaya(a)){ server.send(400,"text/plain","Perintah tidak dikenal."); return; }
    server.send(200,"text/plain",pesanDaya(a));
  });
  server.on("/api/mute",HTTP_POST,[]{ press(); server.send(200,"text/plain","OK"); });
  server.on("/api/ring",HTTP_POST,[]{ toggleRing(); server.send(200,"text/plain","OK"); });
  server.on("/api/update",HTTP_POST,[]{ mulaiUpdate(); server.send(200,"text/plain","OK"); });
  server.on("/api/groups",HTTP_POST,[]{
    if(server.arg("pin")!=pinCode){ server.send(403,"text/plain","PIN salah."); return; }
    if(full || !token.length()){ server.send(409,"text/plain","Simpan token dulu, dan coba saat bak tidak penuh."); return; }
    fonnte("fetch-group");
    server.send(200,"application/json",fonnte("get-whatsapp-group"));
  });
  server.on("/update",HTTP_POST,[]{
    server.send(otaOk?200:400,"text/plain",otaOk?"Berhasil. Alat restart, muat ulang sebentar lagi.":"Gagal: cek PIN, file, dan pastikan bak tidak penuh.");
    if(otaOk){ delay(500); ESP.restart(); }
  },[]{
    HTTPUpload& u=server.upload();
    esp_task_wdt_reset();
    if(u.status==UPLOAD_FILE_START){
      otaOk=false;
      if(server.arg("pin")==pinCode && !full){ manualRing=false; if(passive) ledcWriteTone(0,0); else digitalWrite(BUZ,LOW); Update.begin(UPDATE_SIZE_UNKNOWN); }
    }
    else if(u.status==UPLOAD_FILE_WRITE && Update.isRunning()) Update.write(u.buf,u.currentSize);
    else if(u.status==UPLOAD_FILE_END && Update.isRunning()) otaOk=Update.end(true);
    else if(u.status==UPLOAD_FILE_ABORTED) Update.abort();
  });
  server.on("/api/settings",HTTP_POST,[]{
    int kode; bool rs;
    String m=simpanCfg([](const char* n){ return server.arg(n); },[](const char* n){ return server.hasArg(n); },false,kode,rs);
    server.send(kode,"text/plain",m);
    if(rs){ delay(400); ESP.restart(); }
  });
}

// IP tetap tanpa pengaturan router: tersambung dulu secara otomatis, lalu minta IP yang diinginkan
// jika satu jaringan dengan router. Gagal atau beda jaringan: tetap memakai IP otomatis.
void ipManager(){
  static int st=0; static uint32_t t0=0; static IPAddress want;
  if(!sip.length() || st>=3) return;
  bool up=WiFi.status()==WL_CONNECTED;
  if(st==0 && up){
    if(!want.fromString(sip)){ st=3; return; }
    if(WiFi.localIP()==want){ st=2; return; }
    IPAddress gw=WiFi.gatewayIP(), mk=WiFi.subnetMask();
    if(((uint32_t)want & (uint32_t)mk) != ((uint32_t)gw & (uint32_t)mk)){ st=3; return; }   // beda jaringan
    WiFi.config(want, gw, mk, gw, IPAddress(8,8,8,8));
    WiFi.reconnect(); st=1; t0=millis();
  } else if(st==1){
    if(up && WiFi.localIP()==want){ MDNS.end(); MDNS.begin("bathtub"); st=2; }
    else if(millis()-t0>15000){ WiFi.config(IPAddress(),IPAddress(),IPAddress()); WiFi.reconnect(); st=3; }   // gagal: kembali otomatis
  }
}

void setup(){
  setCpuFrequencyMhz(80);              // hemat daya, lebih dingin
  pinMode(TRIG,OUTPUT); pinMode(ECHO,INPUT); pinMode(BUZ,OUTPUT); pinMode(LED,OUTPUT);
  attachInterrupt(digitalPinToInterrupt(ECHO),onEcho,CHANGE);
  pinMode(PAKU_KIRIM,OUTPUT); digitalWrite(PAKU_KIRIM,LOW); pinMode(PAKU_BACA,INPUT);
  pinMode(BOOTBTN,INPUT_PULLUP);
  pinMode(BTN,INPUT_PULLUP);
  // Kenali otomatis saat dinyalakan: TTP223 menahan pin di LOW saat diam, tombol tekan membiarkannya HIGH
  if(esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_UNDEFINED){ delay(600); sentuh=digitalRead(BTN)==LOW; }
  if(sentuh) pinMode(BTN,INPUT_PULLDOWN);
  bool baruHidup=false;
  if(mati){                            // sedang dimatikan: hanya sentuhan/tekanan 5 detik yang menyalakan
    if(esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_GPIO){
      uint32_t t=millis(); while(ditekan() && millis()-t<5000) delay(20);
      if(millis()-t>=5000){ mati=false; baruHidup=true; }
    }
    if(mati) matiTotal();
  }
  pref.begin("tub");
  emptyCm=pref.getFloat("e",63); fullCm=pref.getFloat("f",20); resetCm=pref.getFloat("r",25);
  riseCm=pref.getFloat("up",2); token=pref.getString("tk",""); groupId=pref.getString("gr","");
  schOn=pref.getBool("sc",false); s1=pref.getInt("s1",1320); s2=pref.getInt("s2",300);
  tz=pref.getInt("tz",7); manMin=pref.getInt("mn",60);
  pinCode=pref.getString("pin","110610"); url=pref.getString("url",""); key=pref.getString("key",""); nearCm=pref.getFloat("nr",25); apkUrl=pref.getString("apk",apkUrl);
  sip=pref.getString("sip","192.168.1.100"); holdSec=pref.getInt("hd",5); chkMin=pref.getInt("ck",3); deltaCm=pref.getFloat("dl",2);
  ringSec=pref.getInt("rg",60); snzMin=pref.getInt("sz",2); nearSec=pref.getInt("ns",10); emgCm=pref.getFloat("em",1); tundaSec=pref.getInt("td",5); bisu=pref.getBool("bs",false); tenangSec=pref.getInt("tg",20); ovrCm=pref.getFloat("ov",47); bakCm=pref.getFloat("bk",50);
  setelWa(wa1,pref.getString("w1",""),WA1_BAWAAN); setelWa(wa2,pref.getString("w2",""),WA2_BAWAAN); waMati=pref.getBool("wm",false);
  pakuOn=pref.getBool("pk",false); pakuAmbang=pref.getInt("amb",500);
  char z[12]; snprintf(z,sizeof z,"UTC-%d",tz); setenv("TZ",z,1); tzset();
  passive=pref.getBool("bz",false);
  if(passive){ ledcSetup(0,2000,8); ledcAttachPin(BUZ,0); }
  if(baruHidup){                       // tanda menyala lagi: buzzer dan LED sekali
    digitalWrite(LED,HIGH); if(passive) ledcWriteTone(0,2000); else digitalWrite(BUZ,HIGH);
    delay(300);
    digitalWrite(LED,LOW); if(passive) ledcWriteTone(0,0); else digitalWrite(BUZ,LOW);
  }
  auto cause=esp_sleep_get_wakeup_cause();
  if(cause==ESP_SLEEP_WAKEUP_GPIO){
    manualEnd=0; woke=inWindow(); chirp=millis();
    tungguLepas();
  }
  else if(cause==ESP_SLEEP_WAKEUP_TIMER && asleep()){
    float d=measure();
    bool kenaPaku=false;
    if(pakuOn){ int n=0; for(int i=0;i<5;i++){ if(bacaPaku()>=pakuAmbang) n++; delay(100); } kenaPaku=n>=5; }
    bool kenaUs=d>0 && d<=fullCm;
    if(kenaUs || kenaPaku){            // penuh saat tidur: bangun dan bunyikan
      if(d>0) dist=d;
      usFull=kenaUs; pakuFull=kenaPaku; pakuSejak=millis(); full=true; if(!bisu){ if(passive) ledcWriteTone(0,1200); else digitalWrite(BUZ,HIGH); }
    } else {
      if(d>0 && fabs(d-lastD)>=deltaCm){ moving=true; calm=0; lastD=d; }
      else if(moving && ++calm>=3) moving=false;
      goSleep();
    }
  }
  WiFi.mode(WIFI_STA);
  wm.setConfigPortalBlocking(false);
  wm.setConnectTimeout(8);
  wm.setConfigPortalTimeout(180);
  wm.autoConnect("SmartBathtub-Setup");
  WiFi.setTxPower(WIFI_POWER_11dBm);   // naikkan jika sinyal lemah
  WiFi.setSleep(true);                 // modem sleep
  setClock();
  routes();
  xTaskCreate(waTask,"wa",12288,NULL,1,NULL);
  xTaskCreate(wsTask,"ws",12288,NULL,1,NULL);
  esp_task_wdt_init(60,true); esp_task_wdt_add(NULL);   // program macet 60 detik: alat restart sendiri
}

void loop(){
  uint32_t now=millis();
  esp_task_wdt_reset();
  wm.process();
  ipManager();
  if(remotePause){ remotePause=false; press(); ackPress=true; }   // jeda jarak jauh = sama dengan tombol fisik
  if(remoteRing){ remoteRing=false; toggleRing(); ackPress=true; }
  if(remoteUpdate){ remoteUpdate=false; mulaiUpdate(); ackPress=true; }
  button();
  if(mintaMati && now-mintaMati>1500 && upState!=1 && upState!=2 && upState!=3 && !Update.isRunning()){
    if(passive) ledcWriteTone(0,0); else digitalWrite(BUZ,LOW);
    if(wsUp){ sleepSecs=315360000L; wsForce=true; for(int i=0;i<40 && wsForce;i++) delay(50); delay(400); }   // server tidak menganggap alat bermasalah
    mati=true; manualEnd=0; matiTotal();
  }
  if(now-tSense>=70){ tSense=now; readSensor(); cekSensor(); cekIsi(); }
  cekPaku();
  // Tidur manual langsung; jadwal menunggu 2 menit agar pengaturan sempat dibuka
  if(asleep() && !full && !manualRing && upState!=1 && upState!=2 && upState!=3 && !Update.isRunning() && (manualEnd || (now>120000 && rbn>=5))){
    delay(80);                         // selesaikan bip
    lastD=dist; moving=false; goSleep(true);
  }
  // bip putus-putus
  bool ring=full && buzOn, tes=chirp && millis()-chirp<60;
  // Snooze: tidak ada yang menekan jeda, bunyi berhenti sebentar lalu mengulang. Tidak berlaku saat darurat.
  static uint32_t ringT0=0, tUlang=0, tWa=0; static bool ringing=false, lastNight=false, lastEm=false;
  bool night=schOn && inWindow();
  if(!ring){ ringing=false; snoozed=false; pend&=~32; }
  else if(night && !lebih){
    // bunyi sekali selama ringSec; saat darurat mulai, bunyi sekali lagi; setelah itu senyap (bip berkala)
    if(!ringing || !lastNight){ ringing=true; ringT0=now; tUlang=now; tWa=now; }
    else if(emergency && !lastEm) ringT0=now;
    snoozed = now-ringT0 >= ringSec*1000UL;
    if(kirimPenuh && now-tUlang>=ULANG_MS){ tUlang=now; catat(5); }
    if(kirimPenuh && now-tWa>=ULANG_WA_MS){ tWa=now; waUlang=true; waPending=true; }
  }
  else if(emergency || lebih){ ringing=false; snoozed=false; }
  else{
    if(!ringing || lastNight){ ringing=true; ringT0=now; }
    snoozed = snzMin>0 && (now-ringT0)%((ringSec+snzMin*60)*1000UL) >= ringSec*1000UL;
  }
  lastNight=night; lastEm=emergency;
  if(buzOn) otomatis=false;
  senyap = ring && night && snoozed;
  snzLeft = (snoozed && !night) ? (int)(((ringSec+snzMin*60)*1000UL - (now-ringT0)%((ringSec+snzMin*60)*1000UL))/1000)+1 : 0;
  if(manualRing && now-manualT0>=ringSec*1000UL){ manualRing=false; wsForce=true; }   // bunyi manual mati sendiri
  bool loud=(ring && !snoozed) || manualRing, fast=ring && emergency && !snoozed;
  // Hampir penuh: dua bip pendek tiap nearSec detik
  bool dua=false;
  if(nearSec>0 && nearSent && !full && !nearMute && !sensorErr){ uint32_t x=now%(nearSec*1000UL); dua = x<100 || (x>=200 && x<300); }
  if(senyap){ uint32_t x=now%((nearSec>0?nearSec:10)*1000UL); dua = x<100 || (x>=200 && x<300); }
  beepNear = nearSec>0 && nearSent && !full && !nearMute && !sensorErr;
  if(bisu) loud=fast=dua=false;             // buzzer alarm dimatikan; bip tanda sentuh tetap ada
  if(passive){                              // sirene naik 500-1700 Hz tiap detik; darurat: dua nada cepat
    if(fast) ledcWriteTone(0,(now%200)<100?2400:1600); else if(loud) ledcWriteTone(0,500+(now%1000)*1.2);
    else if(tes||dua) ledcWriteTone(0,2000); else ledcWriteTone(0,0);
  } else digitalWrite(BUZ,(fast ? (now%200)<100 : loud && (now%1000)<500) || tes || dua);
  digitalWrite(LED, !buzOn || (sensorErr && (now%400)<200));

  bool up=WiFi.status()==WL_CONNECTED;
  if(up && !serverUp && !wm.getConfigPortalActive()){
    server.begin(); MDNS.begin("bathtub"); serverUp=true;
    Serial.println(WiFi.localIP());
  }
  if(serverUp) server.handleClient(); prosesJauh();
  cekWifi(up);
  if(!up && !wm.getConfigPortalActive() && now-tWifi>30000){ tWifi=now; WiFi.begin(); }
  delay(5);                        // beri waktu CPU istirahat
}
