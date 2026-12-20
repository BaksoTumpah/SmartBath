#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_sleep.h>
#include <algorithm>
#include "page.h"

const int TRIG=6, ECHO=7, BUZ=4, BTN=5, LED=10;
String pinCode="110610";           // bisa diganti di Pengaturan
volatile bool remotePause=false;

WebServer server(80);
float chipT(){ float t=temperatureRead(); return isfinite(t) ? t : -999; }
bool passive=false;   // false = buzzer aktif, true = buzzer pasif (sirene)
WiFiManager wm;
Preferences pref;
float riseCm=2, refDist=0;
float emptyCm=63, fullCm=20, resetCm=25, dist=63;
bool otaOk=false;
bool full=false, buzOn=true, sensorErr=false, serverUp=false;
volatile bool waPending=false;
String token, groupId, url, key, apkUrl="https://github.com/BaksoTumpah/SmartBath/releases/latest/download/SmartBath.apk";
float nearCm=25; bool nearSent=false;
volatile uint8_t pend=0;               // bit0 hampir penuh, bit1 penuh, bit2 habis, bit3 sensor
long sleepSecs=0;                       // dikirim ke server sebelum tidur panjang
struct Ev { uint8_t t; uint32_t ms; };
Ev evlog[20]; int evn=0;
void catat(int bit){ pend|=(1<<bit); evlog[evn%20]={(uint8_t)bit,millis()}; evn++; }   // antrean kirim + riwayat
float lvl=0, cand=0; int candN=0, fullN=0, resetN=0, nearN=0, emptyN=0; bool hadWater=false, errSent=false;
const int NB=15;                        // jendela 3 detik untuk menyaring riak
float buf[NB]; int n=0, idx=0;
uint32_t tSense=0, tOk=0, tWifi=0, tDown=0;

void readSensor(){
  digitalWrite(TRIG,LOW); delayMicroseconds(3);
  digitalWrite(TRIG,HIGH); delayMicroseconds(10); digitalWrite(TRIG,LOW);
  float d=pulseIn(ECHO,HIGH,25000)*0.01715f;
  if(d<2 || d>400){
    sensorErr=millis()-tOk>3000;
    if(sensorErr && !errSent){ errSent=true; catat(3); }
    return;
  }
  tOk=millis(); sensorErr=false;
  if(errSent){ errSent=false; pend&=~8; }
  buf[idx]=d; idx=(idx+1)%NB; if(n<NB) n++;
  if(n<NB) return;
  float s[NB]; memcpy(s,buf,sizeof s); std::sort(s,s+NB); float m=s[NB/2];
  // Riak dan gelombang: ikuti perubahan wajar, lonjakan >3 cm harus bertahan 8 detik
  if(lvl==0) lvl=m;
  else if(fabs(m-lvl)<=3){ lvl=m; candN=0; }
  else {
    if(candN>0 && fabs(m-cand)<=2) candN++; else { cand=m; candN=1; }
    if(candN>=40){ lvl=cand; candN=0; }
  }
  dist=lvl;
  // Penuh harus bertahan 2 detik, siaga lagi 5 detik
  if(!full){
    if(lvl<=fullCm){ if(++fullN>=10){ full=true; waPending=true; catat(1); pend&=~1; fullN=0; } } else fullN=0;
  } else {
    if(lvl>=resetCm){ if(++resetN>=25){ full=false; waPending=false; pend&=~2; resetN=0; } } else resetN=0;
  }
  // Hampir penuh
  if(!nearSent){
    if(lvl<=nearCm){ if(++nearN>=10){ nearSent=true; nearN=0; if(!full) catat(0); } } else nearN=0;
  } else if(lvl>=nearCm+3){ nearSent=false; pend&=~1; }
  // Air habis: pernah ada air >12 cm, lalu tinggi <=3 cm selama 10 detik
  float hgt=emptyCm-lvl;
  if(hgt>12){ hadWater=true; emptyN=0; }
  else if(hadWater && hgt<=3){ if(++emptyN>=50){ catat(2); hadWater=false; emptyN=0; } }
  else emptyN=0;
  if(!full) buzOn=true;                  // air sudah turun: siaga lagi
  else if(!buzOn){
    if(dist>refDist) refDist=dist;        // ikuti titik air terendah
    else if(refDist-dist>=riseCm) buzOn=true;  // naik lagi: bunyi
  }
}

// Task terpisah agar pengiriman WA tidak menahan alarm dan tombol
void sendPush(){
  static uint32_t last=0;
  if(!pend || WiFi.status()!=WL_CONNECTED || !url.length() || millis()-last<3000) return;
  last=millis();
  static const char* ev[]={"near","full","empty","sensor","test"};
  static const int order[]={1,0,2,3,4};     // penuh didahulukan
  int i=-1; for(int k=0;k<5;k++) if(pend&(1<<order[k])){ i=order[k]; break; }
  if(i<0) return;
  WiFiClientSecure c; c.setInsecure(); HTTPClient h; h.setTimeout(5000);
  if(h.begin(c,url)){
    h.addHeader("X-Key",key);
    if(h.POST(ev[i])==200) pend&=~(1<<i);
    h.end();
  }
}
volatile uint32_t fastUntil=0;           // server memberi tahu bila ada yang sedang memantau
void sendStatus(bool force=false){
  static uint32_t last=0;
  bool fast = fastUntil && millis()<fastUntil;
  uint32_t gap = fast ? 1500 : (full ? 3000 : 15000);   // dipantau: cepat; tidak: hemat panas dan kuota
  if(WiFi.status()!=WL_CONNECTED || !url.length() || (!force && millis()-last<gap)) return;
  last=millis();
  char j[240];
  snprintf(j,sizeof j,"{\"d\":%.1f,\"e\":%.0f,\"f\":%.0f,\"full\":%d,\"on\":%d,\"err\":%d,\"t\":%.1f,\"ip\":\"%s\",\"sl\":%ld}",
    dist,emptyCm,fullCm,full,buzOn,sensorErr,chipT(),WiFi.localIP().toString().c_str(),sleepSecs);
  static WiFiClientSecure c; static bool ready=false;   // koneksi dipakai ulang: cepat dan tidak panas
  if(!ready){ c.setInsecure(); ready=true; }
  HTTPClient h; h.setReuse(true); h.setTimeout(4000);
  if(h.begin(c,url+"/status")){
    h.addHeader("X-Key",key);
    int code=h.POST(j);
    if(code==200){
      String r=h.getString();
      if(r.indexOf("pause")>=0) remotePause=true;
      fastUntil = r.indexOf("fast")>=0 ? millis()+45000 : 0;
    } else c.stop();
    h.end();
  }
}
void waTask(void*){
  for(;;){
    sendStatus();
    sendPush();                           // tidak bergantung pada WhatsApp
    static uint32_t lw=0;
    if(waPending && millis()-lw>2000 && WiFi.status()==WL_CONNECTED && token.length() && groupId.length()){ lw=millis();
      WiFiClientSecure c; c.setInsecure();
      HTTPClient h;
      if(h.begin(c,"https://api.fonnte.com/send")){
        h.addHeader("Authorization",token);
        h.addHeader("Content-Type","application/x-www-form-urlencoded");
        int code=h.POST("target="+groupId+"&message=PERINGATAN! Air bak mandi sudah penuh.");
        // Hanya sekali per kejadian, agar tidak spam
        if(code>0) waPending=false;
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
  if(full && buzOn){ buzOn=false; refDist=dist; }
  else if(asleep() && !full){ manualEnd=0; woke=inWindow(); chirp=millis(); }
  else chirp=millis();                    // bip pendek untuk tes
}
void setClock(){ configTime(tz*3600,0,"pool.ntp.org"); }
int toMin(const String& v){ return v.substring(0,2).toInt()*60+v.substring(3,5).toInt(); }

void button(){
  static bool raw=false, st=false, held=false; static uint32_t tc=0, td=0;
  bool r=digitalRead(BTN)==LOW;
  if(r!=raw){ raw=r; tc=millis(); }
  if(millis()-tc>40 && r!=st){
    st=r;
    if(st){ td=millis(); held=false; }
    else if(!held){
      if(millis()-td>=holdSec*1000UL){ manualEnd=time(nullptr)+manMin*60; chirp=millis(); }  // tahan sesuai pengaturan
      else press();
    }
  }
  if(st && !held && millis()-td>10000){ held=true; pref.remove("pin"); wm.resetSettings(); ESP.restart(); }
}

float measure(){
  float s[9]; int k=0;
  for(int i=0;i<9;i++){
    digitalWrite(TRIG,LOW); delayMicroseconds(3);
    digitalWrite(TRIG,HIGH); delayMicroseconds(10); digitalWrite(TRIG,LOW);
    float d=pulseIn(ECHO,HIGH,25000)*0.01715f;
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
  if(announce && total>0 && WiFi.status()==WL_CONNECTED && url.length()){ sleepSecs=total; sendStatus(true); }  // beri tahu server: tidur sengaja
  while(digitalRead(BTN)==LOW) delay(10);
  esp_sleep_enable_timer_wakeup(sec*1000000ULL);
  esp_deep_sleep_enable_gpio_wakeup(1ULL<<BTN,ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

void routes(){
  server.on("/",[]{ server.send_P(200,"text/html",PAGE); });
  server.on("/api/status",[]{
    float h=max(0.0f,emptyCm-dist), p=min(100.0f,h/(emptyCm-fullCm)*100);
    String g=groupId; g.replace("\"","");
    char j[860];
    snprintf(j,sizeof j,"{\"d\":%.1f,\"t\":%.1f,\"h\":%.1f,\"p\":%.1f,\"full\":%d,\"on\":%d,\"err\":%d,\"zz\":%d,"
      "\"cfg\":{\"empty\":%.0f,\"full\":%.0f,\"reset\":%.0f,\"rise\":%.0f,\"group\":\"%.60s\","
      "\"sch\":%d,\"s1\":\"%02d:%02d\",\"s2\":\"%02d:%02d\",\"tz\":%d,\"man\":%d,\"chk\":%d,\"dlt\":%.0f,\"hold\":%d,\"near\":%.0f,\"url\":\"%.100s\",\"apk\":\"%.110s\",\"bz\":%d}}",
      dist,chipT(),h,p,full,buzOn,sensorErr,asleep()&&!full,emptyCm,fullCm,resetCm,riseCm,g.c_str(),schOn,s1/60,s1%60,s2/60,s2%60,tz,manMin,chkMin,deltaCm,holdSec,nearCm,url.c_str(),apkUrl.c_str(),passive);
    server.send(200,"application/json",j);
  });
  server.on("/api/events",[]{
    static const char* N[]={"near","full","empty","sensor","test"};
    String o="[";
    for(int i=0;i<min(evn,20);i++){
      Ev&e=evlog[(evn-1-i)%20];
      if(i) o+=",";
      o+="{\"t\":\""+String(N[e.t])+"\",\"ago\":"+String((millis()-e.ms)/1000)+"}";
    }
    server.send(200,"application/json",o+"]");
  });
  server.on("/api/test",HTTP_POST,[]{ catat(4); server.send(200,"text/plain","OK"); });
  server.on("/api/mute",HTTP_POST,[]{ press(); server.send(200,"text/plain","OK"); });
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
    if(u.status==UPLOAD_FILE_START){
      otaOk=false;
      if(server.arg("pin")==pinCode && !full){ if(passive) ledcWriteTone(0,0); else digitalWrite(BUZ,LOW); Update.begin(UPDATE_SIZE_UNKNOWN); }
    }
    else if(u.status==UPLOAD_FILE_WRITE && Update.isRunning()) Update.write(u.buf,u.currentSize);
    else if(u.status==UPLOAD_FILE_END && Update.isRunning()) otaOk=Update.end(true);
    else if(u.status==UPLOAD_FILE_ABORTED) Update.abort();
  });
  server.on("/api/settings",HTTP_POST,[]{
    if(server.arg("pin")!=pinCode){ server.send(403,"text/plain","PIN salah."); return; }
    float e=server.arg("empty").toFloat(), f=server.arg("full").toFloat(), r=server.arg("reset").toFloat();
    if(f<3 || r<=f || e<=r || e>400){ server.send(400,"text/plain","Urutan harus: penuh < reset < kosong."); return; }
    emptyCm=e; fullCm=f; resetCm=r;
    pref.putFloat("e",e); pref.putFloat("f",f); pref.putFloat("r",r);
    float up=server.arg("rise").toFloat();
    if(up>=1 && up<=20){ riseCm=up; pref.putFloat("up",up); }
    if(server.arg("token").length()){ token=server.arg("token"); pref.putString("tk",token); }
    bool needRestart=false, nb=server.arg("bz")=="1";
    if(nb!=passive){ pref.putBool("bz",nb); needRestart=true; }
    String np=server.arg("newpin");
    if(np.length()>=4 && np.length()<=8){ pinCode=np; pref.putString("pin",np); }
    url=server.arg("url"); if(url.endsWith("/")) url.remove(url.length()-1); url.replace("\"",""); pref.putString("url",url);
    if(server.arg("key").length()){ key=server.arg("key"); pref.putString("key",key); }
    float nr=server.arg("near").toFloat(); if(nr>0){ nearCm=nr; pref.putFloat("nr",nr); }
    apkUrl=server.arg("apk"); apkUrl.replace("\"",""); pref.putString("apk",apkUrl);
    groupId=server.arg("group"); pref.putString("gr",groupId);
    schOn=server.hasArg("sch"); s1=toMin(server.arg("s1")); s2=toMin(server.arg("s2"));
    tz=constrain(server.arg("tz").toInt(),7,9); manMin=constrain(server.arg("man").toInt(),1,1440);
    pref.putBool("sc",schOn); pref.putInt("s1",s1); pref.putInt("s2",s2); pref.putInt("tz",tz); pref.putInt("mn",manMin);
    chkMin=constrain(server.arg("chk").toInt(),1,10); deltaCm=constrain(server.arg("dlt").toFloat(),1.0f,10.0f);
    holdSec=constrain(server.arg("hold").toInt(),2,9); pref.putInt("hd",holdSec);
    pref.putInt("ck",chkMin); pref.putFloat("dl",deltaCm);
    woke=false; setClock();
    server.send(200,"text/plain",needRestart?"Tersimpan. Alat restart sebentar.":"Tersimpan.");
    if(needRestart){ delay(400); ESP.restart(); }
  });
}

void setup(){
  setCpuFrequencyMhz(80);              // hemat daya, lebih dingin
  pinMode(TRIG,OUTPUT); pinMode(ECHO,INPUT); pinMode(BUZ,OUTPUT); pinMode(LED,OUTPUT);
  pinMode(BTN,INPUT_PULLUP);
  pref.begin("tub");
  emptyCm=pref.getFloat("e",63); fullCm=pref.getFloat("f",20); resetCm=pref.getFloat("r",25);
  riseCm=pref.getFloat("up",2); token=pref.getString("tk",""); groupId=pref.getString("gr","");
  schOn=pref.getBool("sc",false); s1=pref.getInt("s1",1320); s2=pref.getInt("s2",300);
  tz=pref.getInt("tz",7); manMin=pref.getInt("mn",60);
  pinCode=pref.getString("pin","110610"); url=pref.getString("url",""); key=pref.getString("key",""); nearCm=pref.getFloat("nr",25); apkUrl=pref.getString("apk",apkUrl);
  holdSec=pref.getInt("hd",5); chkMin=pref.getInt("ck",3); deltaCm=pref.getFloat("dl",2);
  char z[12]; snprintf(z,sizeof z,"UTC-%d",tz); setenv("TZ",z,1); tzset();
  passive=pref.getBool("bz",false);
  if(passive){ ledcSetup(0,2000,8); ledcAttachPin(BUZ,0); }
  auto cause=esp_sleep_get_wakeup_cause();
  if(cause==ESP_SLEEP_WAKEUP_GPIO){
    manualEnd=0; woke=inWindow(); chirp=millis();
    while(digitalRead(BTN)==LOW) delay(10);
  }
  else if(cause==ESP_SLEEP_WAKEUP_TIMER && asleep()){
    float d=measure();
    if(d>0 && d<=fullCm){              // penuh saat tidur: bangun dan bunyikan
      dist=d; full=true; waPending=true; catat(1); if(passive) ledcWriteTone(0,1200); else digitalWrite(BUZ,HIGH);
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
  xTaskCreate(waTask,"wa",8192,NULL,1,NULL);
}

void loop(){
  uint32_t now=millis();
  wm.process();
  if(remotePause){ remotePause=false; if(full && buzOn){ buzOn=false; refDist=dist; } }
  button();
  if(now-tSense>=200){ tSense=now; readSensor(); }
  // Tidur manual langsung; jadwal menunggu 2 menit agar pengaturan sempat dibuka
  if(asleep() && !full && !Update.isRunning() && (manualEnd || (now>120000 && n>=5))){
    delay(80);                         // selesaikan bip
    lastD=dist; moving=false; goSleep(true);
  }
  // bip putus-putus
  bool ring=full && buzOn, tes=chirp && millis()-chirp<60;
  if(passive){                              // sirene naik 500-1700 Hz tiap detik
    if(ring) ledcWriteTone(0,500+(now%1000)*1.2); else if(tes) ledcWriteTone(0,2000); else ledcWriteTone(0,0);
  } else digitalWrite(BUZ,(ring && (now%1000)<500) || tes);
  digitalWrite(LED, !buzOn || (sensorErr && (now%400)<200));

  bool up=WiFi.status()==WL_CONNECTED;
  if(up && !serverUp && !wm.getConfigPortalActive()){
    server.begin(); MDNS.begin("bathtub"); serverUp=true;
    Serial.println(WiFi.localIP());
  }
  if(serverUp) server.handleClient();
  if(!up && !wm.getConfigPortalActive() && now-tWifi>30000){ tWifi=now; WiFi.begin(); }
  delay(5);                        // beri waktu CPU istirahat
}
