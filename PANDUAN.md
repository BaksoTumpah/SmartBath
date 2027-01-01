# Panduan SmartBath (versi 17.5, 26 Desember 2026)

Untuk pemula. Kerjakan berurutan dari atas, jangan loncat. Nama menu situs bisa sedikit berbeda bila tampilannya diperbarui.

## Ringkasan: yang harus kamu kerjakan sendiri
1. Belanja komponen dan rakit (bagian 1 dan 2).
2. Buat proyek Firebase (bagian 3) dan akun Cloudflare (bagian 4).
3. Isi 6 "secret" di GitHub (bagian 5). Sesudah itu semuanya OTOMATIS: setiap ada perubahan kode, firmware, aplikasi, dan server dibangun dan dipasang sendiri.
4. Pasang firmware pertama lewat kabel, sambungkan Wi-Fi, isi Pengaturan (bagian 6 sampai 8).
5. Pasang aplikasi dan uji (bagian 9 dan 10).

Catat di kertas dan jangan dibagikan: **WORKER_KEY** (sandi alat) dan **WORKER_VIEW** (sandi memantau). Buat dua yang berbeda, minimal 12 karakter.

## 1. Belanja
ESP32-C3 Super Mini, sensor HC-SR04, buzzer (lihat bagian 2), sensor sentuh TTP223 (atau tombol tekan), LED (opsional), resistor 100, 330, 1k, 2k, 10k, kapasitor 100nF dan 100uF, kabel 4 inti, charger USB 5V, kotak plastik. Untuk buzzer 12V tambah modul MT3608 dan transistor S8050 atau 2N2222.

## 2. Merakit
Ikuti gambar `hardware/skema.png` di repo. Hal wajib:
- ECHO sensor lewat resistor 1k dan 2k seperti gambar. Sensor memakai 5V.
- Sensor sentuh TTP223: VCC ke **3V3** (jangan 5V), I/O ke GPIO5, GND ke GND. Pad solder A dan B dibiarkan terbuka. Resistor 10k lama di GPIO5 dilepas. Alat mengenali sensor saat dinyalakan, jadi cabut lalu pasang listrik setelah memasang.
- Kalau tetap memakai tombol tekan: GPIO5 ke tombol ke GND, plus resistor 10k dari GPIO5 ke 3V3.
- Dengan TTP223, hapus PIN dan Wi-Fi dilakukan dengan menahan tombol BOOT di papan 10 detik.
- Semua GND disatukan.
- Sensor menghadap lurus ke air, jauh dari aliran keran dan dinding.

**Buzzer kecil 3V (paling sederhana):** GPIO4 > resistor 100 ohm > kaki (+) buzzer, kaki (-) ke GND. Tanpa MT3608 dan transistor. Arus buzzer harus di bawah sekitar 20 mA.
**Buzzer 12V (MT3608 + 2N2222):**
1. Beri MT3608 5V di IN+ dan GND di IN-. Ukur OUT+ dengan multimeter, putar potensio sampai 12,0V. Buzzer belum disambung.
2. OUT+ ke kaki (+) buzzer. Kaki (-) buzzer ke kolektor 2N2222. Emitor ke GND.
3. GPIO4 lewat 1k ke basis. Resistor 10k dari basis ke GND.
4. Dioda 1N4148 atau 1N4007 sejajar buzzer, sisi bergaris ke +12V.
5. Kapasitor 470uF di input 5V, 100uF 25V di output 12V.

Urutan kaki 2N2222 berbeda antar pabrik (PN2222A: E-B-C, P2N2222A: C-B-E, sisi rata menghadapmu). Cek datasheet atau mode hFE multimeter. Output step-up tidak boleh disambung ke pin ESP32.
**Sirene "niu-niu":** perlu buzzer **pasif**. Pilih di Pengaturan > Alarm > Jenis buzzer.

### Sensor paku (opsional)
Gambar: `hardware/skema-paku.png`. Paku A ditempel jauh di bawah batas penuh, ke GPIO3 lewat 1k. Paku B menggantung tepat di batas penuh, ke GPIO1 lewat 1k, dengan 10k dari GPIO1 ke GND. Wiring HC-SR04 tidak berubah.
Buka Pengaturan > **Cek data sensor paku**, catat nilai saat kering, basah habis disiram, dan terendam. Isi ambang di antara nilai basah dan terendam, centang **Pakai sensor paku**, lalu simpan.

## 3. Firebase (untuk notifikasi)
1. console.firebase.google.com > **Create project**, nama `smart-bak`. Analytics boleh dimatikan.
2. Tekan ikon Android. Package name ketik persis: `id.smartbak.smartbak`.
3. Unduh `google-services.json`. Jangan ganti namanya.
4. Gerigi > **Project settings > Service accounts > Generate new private key**. File JSON ini RAHASIA: simpan di HP, hanya dipakai sebagai secret GitHub, jangan diunggah sebagai file.

## 4. Cloudflare (server realtime)
Tidak perlu membuat Worker atau database sendiri. Kamu hanya membuat kunci akses, lalu GitHub yang memasang server.
1. Daftar di dash.cloudflare.com (gratis, tanpa kartu).
2. Buka **Workers & Pages** sekali supaya akun punya alamat `workers.dev` (ikuti petunjuknya jika diminta memilih nama subdomain).
3. Foto kecil di pojok > **My Profile > API Tokens > Create Token** > template **Edit Cloudflare Workers** > Continue > Create Token. Salin token-nya (hanya tampil sekali).
4. **Account ID**: ada di halaman Workers & Pages (panel kanan), atau di URL dashboard setelah `dash.cloudflare.com/`. Salin.
Worker lama (`tiny-sun-…`) dan database D1 lama tidak dipakai lagi. Boleh dihapus.

## 5. GitHub (sekali saja)
Repo `BaksoTumpah/SmartBath` sudah berisi semua kode. Buka **Settings > Secrets and variables > Actions > New repository secret**, lalu buat enam secret ini:

| Name | Isi |
|---|---|
| `GOOGLE_SERVICES_JSON` | seluruh isi `google-services.json` (3.3) |
| `FIREBASE_SERVICE_ACCOUNT` | seluruh isi private key JSON (3.4) |
| `CLOUDFLARE_API_TOKEN` | token dari 4.3 |
| `CLOUDFLARE_ACCOUNT_ID` | Account ID dari 4.4 |
| `WORKER_KEY` | sandi alat buatanmu |
| `WORKER_VIEW` | sandi memantau buatanmu |
| `APKSWIFT_USER` | nama pengguna developer ApkSwift (agar rilis otomatis terkirim) |
| `APKSWIFT_PASS` | sandi developer ApkSwift |
| `ANDROID_KEYSTORE_B64` | isi berkas keystore (base64) agar update APK bisa menimpa versi lama |

Lalu tab **Actions > build > Run workflow**. Tunggu semua job hijau (belasan menit). Hasilnya:
- **Releases > Versi terbaru**: `SmartBath.apk` (satu file untuk semua HP Android 7 ke atas, 64-bit maupun 32-bit), `firmware-merged.bin` (pemasangan PERTAMA), `firmware-ota.bin` (update).
- Server otomatis terpasang. Alamatnya: Cloudflare > Workers & Pages > **smartbath** (atau di log job `worker`): `https://smartbath.NAMAMU.workers.dev`. Buka di Chrome, harus muncul halaman SmartBath.
Repo ini publik: jangan pernah mengunggah file private key sebagai file, dan ganti PIN bawaan di bagian 8.

### 5b. Alamat smartbath.web.app (opsional)
1. Firebase Console > **Build > Hosting > Get started** (lewati langkah perintah komputer) > **Add another site** > ID `smartbath`. Jika sudah dipakai orang lain, pilih nama lain dan ubah `"site"` di `firebase.json`.
2. console.cloud.google.com > proyek yang sama > **IAM & Admin > IAM** > akun `firebase-adminsdk-…` > pensil > **Add another role** > `Firebase Hosting Admin` > Save.
3. Jalankan ulang build. Buka alamat situsmu (misalnya `bathpintar.web.app`). Alamat server (workers.dev) dan **sandi memantau** (WORKER_VIEW, bukan kunci alat) bisa diisi kapan saja lewat **ikon gerigi** di pojok kanan atas, dan tersimpan di browser. Kunci alat (WORKER_KEY) hanya dipakai ESP32 di Pengaturan alat.

## 6. Pasang firmware pertama (pakai kabel)
File `firmware-merged.bin`, alamat `0x0`, chip ESP32-C3.
- Laptop (paling pasti): espressif.github.io/esptool-js di Chrome, colok ESP32, Connect, alamat `0x0`, pilih file, Program.
- HP: kabel OTG dan aplikasi flasher yang mendukung ESP32-C3 (tidak semua cocok).
Jika tidak terdeteksi, tahan tombol BOOT sambil mencolok. File ini menghapus pengaturan lama.

## 7. Sambungkan Wi-Fi rumah
1. HP sambung ke Wi-Fi `SmartBathtub-Setup`.
2. Buka `192.168.4.1`, pilih Wi-Fi rumah (2,4 GHz), isi password, simpan. Di sini hanya ada pengaturan Wi-Fi.
3. Alat otomatis meminta IP tetap `192.168.1.100` setelah tersambung, tanpa perlu mengunci IP di router. Bisa diubah di Pengaturan > Jaringan (kosongkan untuk IP otomatis). Syarat: router memakai jaringan 192.168.1.x dan IP itu belum dipakai perangkat lain. Jika tidak cocok, alat tetap memakai IP otomatis; lihat IP-nya di daftar perangkat router atau coba `bathtub.local`.

## 8. Pengaturan (tombol gerigi di halaman alat)
| Kolom | Isi |
|---|---|
| Tinggi sensor dari dasar | 63 (dasar bak bagian dalam sampai mata sensor) |
| Tinggi air saat penuh | 43 |
| Siaga lagi setelah turun | 5 |
| Peringatan hampir penuh (tinggi air) | 38 |
| Jenis buzzer | Aktif (putus-putus) atau Pasif (sirene) |
| URL Worker | alamat workers.dev dari bagian 5 |
| Kunci alat | sama dengan WORKER_KEY |
| PIN sekarang | 110610 |
| PIN baru | angka buatanmu (4-8 digit) |
Tekan **Simpan pengaturan**. Setiap menyimpan, PIN sekarang harus diisi. Mengganti URL, kunci, atau jenis buzzer membuat alat restart sebentar. Tombol "Unduh aplikasi" hanya muncul di halaman alat lewat Wi-Fi rumah dan butuh internet.

## 9. Aplikasi Android
1. Pasang `SmartBath.apk` (izinkan "sumber tidak dikenal").
2. Buka dengan internet aktif, izinkan notifikasi.
3. Tombol **Alamat alat dan suara notifikasi** (bawah halaman utama, juga ada di layar menyambung): isi IP lokal dan alamat server, lalu tekan **Sambungkan**. Tab **Lokal | Online** ada di bagian atas halaman. Pilih **Online**, masukkan WORKER_VIEW.
4. Di panel yang sama, tekan **Atur suara notifikasi**, lalu nyalakan suara, pop-up, dan layar kunci untuk kategori **Alarm bak**. Di HP Xiaomi/Oppo/Vivo ini WAJIB karena bawaannya senyap.
5. Setelan HP > Aplikasi > SmartBath > baterai: "tidak dibatasi". Izinkan juga "mulai otomatis". Matikan mode jangan ganggu.
6. Dashboard > lonceng > **Kirim notifikasi tes**.

## 10. Uji sebelum dipakai
- [ ] Pengaturan > **Uji sensor sekarang**: harus tertulis "Sensor berfungsi".
- [ ] Tekan tombol saat diam: bip pendek.
- [ ] Tinggi air mencapai peringatan: notifikasi "hampir penuh". Mencapai batas penuh: buzzer bunyi dan notifikasi "penuh".
- [ ] Pakai data seluler: mode Online menampilkan air bergerak dan tombol Jeda bekerja (saat tidak bunyi, Jeda memberi bip tes).
- [ ] Matikan router: buzzer dan tombol tetap normal.

## Cara kerja online
Alat dan semua yang memantau tersambung ke server lewat satu koneksi terus-menerus (WebSocket), jadi data didorong seketika: alat mengirim tiap 0,5 detik saat ada yang memantau, tiap 10 detik saat tidak ada. Jatah gratis Cloudflare hampir tidak terpakai oleh pola ini; tetap cek pemakaian di dashboard Cloudflare sesekali. Server juga menjaga alat: jika tidak ada data lebih dari 5 menit (bukan saat tidur yang disengaja) kamu mendapat notifikasi "server atau alat bermasalah".

## Kecepatan dan kestabilan pembacaan
Sensor diukur sekitar 14 kali per detik. Alarm memakai pemungutan suara dari 12 pengukuran terakhir (sekitar 0,85 detik): buzzer menyala kurang dari 1 detik setelah air atau benda mencapai batas penuh, dan baru dianggap turun setelah hampir semua pengukuran di atas batas siaga. Gelombang dan riak yang hanya sesekali melewati batas tidak membunyikan alarm. Gelombang yang rata-ratanya melewati batas penuh tetap dianggap penuh.
Angka tinggi air di dashboard mengambil kelompok pengukuran terbanyak dari 12 pengukuran terakhir, jadi gema jauh yang hanya sesaat (permukaan air miring karena gelombang) tidak membuat angka jatuh ke 0%. Mendekat diterima cepat; tiba-tiba menjauh lebih dari 6 cm harus bertahan 1,5 detik.
Batas kemampuan: jika aliran keran jatuh terus-menerus di jalur sensor (lebih dari separuh waktu), sensor membaca aliran itu dan alarm palsu bisa muncul. Geser sensor sedikit dari jalur air.

## Notifikasi di HP
| Kejadian | Syarat | Suara |
|---|---|---|
| Hampir penuh | Air mencapai tinggi peringatan selama 2 detik | Alarm |
| Penuh | Air mencapai batas penuh selama 2 detik | Alarm |
| Air habis | Tadinya ada air, lalu tinggi 3 cm atau kurang selama 10 detik | Biasa |
| Sensor bermasalah | Sensor tidak terbaca lebih dari 3 detik | Biasa |
| Server atau alat bermasalah | Tidak ada data dari alat lebih dari 5 menit | Biasa |
Riwayatnya ada di tombol lonceng. Saat alat deep sleep hanya notifikasi penuh yang bisa dikirim. Jika Cloudflare atau Firebase sendiri mati, notifikasi tidak terkirim, tapi buzzer di alat tetap bekerja.

## Suhu alat
Dashboard menampilkan suhu chip (biasanya 10-30 derajat di atas suhu ruang). Warna teks dari biru ke merah. Mulai 70 derajat merah dengan peringatan, 85 derajat "sangat panas". Itu tanda perlu ventilasi atau jarak dari modul step-up.

## 11. Update berikutnya
1. Kode baru dari chat dikirim ke repo, dan build berjalan otomatis. Server ikut diperbarui sendiri.
2. Firmware: gerigi > Update firmware > pilih `firmware-ota.bin`. Pengaturan tetap tersimpan. Di aplikasi, pemilih file Android akan terbuka. Jika tetap tidak bisa, tekan **Alamat alat dan suara notifikasi** > **Update firmware di browser** (membuka Chrome).
3. APK: unduh dari Releases atau tombol unduh di halaman alat. Jika ditolak, hapus aplikasi lama dulu.

## 12. Jika bermasalah
| Gejala | Periksa |
|---|---|
| Actions merah | Log tersimpan di cabang `buildlog-firmware` dan `buildlog-apk` (file log.txt). Salin isinya ke chat. "GOOGLE_SERVICES_JSON belum dibuat": lakukan bagian 5 |
| Job `worker` merah | Token Cloudflare (harus template Edit Cloudflare Workers), Account ID, dan sudah membuka Workers & Pages sekali |
| Online "Masukkan sandi" terus | Isi WORKER_VIEW yang sama dengan secret GitHub |
| Online "Alat offline" | Alat mati atau tidur, URL Worker/Kunci alat di Pengaturan salah, atau internet rumah mati |
| Sensor bermasalah | Pengaturan > Uji sensor sekarang, ikuti petunjuk yang muncul |
| Notifikasi senyap atau tidak muncul | Bagian 9 langkah 4 dan 5; lalu lonceng > Kirim notifikasi tes dan baca pesan hasilnya |
| OTA gagal | PIN, pakai file ota (bukan merged), bak tidak penuh. Di aplikasi: coba **Update firmware di browser** |

## Riwayat perubahan
- v16.8: tombol daya di kiri lonceng. "Matikan daya" menghentikan semua fungsi sampai sensor sentuh ditahan 5 detik (atau listrik dicabut-colok). "Matikan buzzer saja" tetap memantau dan mengirim notifikasi. Keduanya perlu PIN.
- v16.7: alarm hampir penuh dan penuh dijeda otomatis jika air tidak naik (bawaan 20 detik). Di atas batas overload (bawaan 47 cm) alarm hanya bisa dijeda manual.
- v16.6: notifikasi HP dan WhatsApp baru dikirim jika air bertahan di batas selama "Tunggu sebelum kirim notifikasi" (bawaan 5 detik). Buzzer tetap langsung bunyi.
- v16.5: mendukung sensor sentuh TTP223 sebagai tombol jeda (dikenali otomatis).
- v16.4: halaman Online sama dengan Lokal: garis hampir penuh tampil, pengaturan dan diagnosa bisa dari jauh (dengan PIN). Alamat server, kunci, IP tetap, dan upload file manual hanya lewat Lokal.
- v16.3: format APK disesuaikan untuk HP lama (tanda tangan v1 + v2, library dikompres).
- v16.2: APK jadi satu file universal sehingga bisa dipasang di HP 32-bit.
- v16.1: pengingat WhatsApp di jam senyap dijarangkan jadi tiap 10 menit (paket gratis Fonnte 1.000 pesan per bulan).
- v16.0: jam senyap. Berlaku jika "Pakai jadwal" dicentang dan jam sekarang di antara "Mulai tidur" dan "Bangun". Saat penuh, buzzer bunyi selama "Lama bunyi sebelum snooze", lalu bip 2 kali tiap "Bip saat hampir penuh" (10 detik jika 0). Notifikasi HP mengingatkan tiap 2 menit dan WhatsApp tiap 10 menit sampai Jeda alarm ditekan atau air surut. Jika air terus naik (darurat), bunyi panjang diulang sekali. Alat tetap deep sleep, jadi deteksi bisa terlambat sampai "Cek air tiap (menit)".
- v15.9: tampilan halaman menyesuaikan ukuran layar (laptop, tablet, TV).
- v15.8: bacaan lebih jauh dari dasar bak diabaikan (pastikan "Tinggi sensor dari dasar" sesuai aslinya). Pesan WhatsApp memuat link https://bathpintar.web.app. Web bisa dipasang di layar utama: buka di Chrome, tekan "Pasang SmartBath di layar utama" atau menu titik tiga lalu "Tambahkan ke layar utama".
- v15.7: angka ketinggian di dashboard tidak lagi jatuh ke 0% sesaat saat air bergelombang. Alarm tidak berubah. Pasang lewat Update firmware.
- v15.6: tombol "Update firmware dan aplikasi" di Pengaturan (halaman online: di Koneksi server). Alat mengunduh firmware sendiri, aplikasi mengunduh APK lalu meminta konfirmasi pemasangan. Pertama kali, Android meminta izin "pasang aplikasi tidak dikenal". Update ditolak saat air penuh. Alat restart sendiri jika program macet 60 detik, atau Wi-Fi putus 5 menit (berikutnya 10, 20, lalu 30 menit sekali). Versi ini masih harus dipasang manual sekali.
- v15.5: tombol Bunyikan alarm di halaman utama (bunyi mati sendiri setelah "Lama bunyi sebelum snooze", atau lewat tombol Matikan bunyi dan tombol jeda). Persen bisa lebih dari 100 dengan keterangan overload. Baris status alarm: mati, bunyi, snooze, dijeda, darurat. Snooze mati sendiri jika air turun sejauh "Alarm siaga lagi setelah air turun". Jika alat tidak terjangkau di mode Lokal, aplikasi pindah ke Online dan tab pilihan terakhir tetap diingat. Pasang firmware baru lewat Update firmware.
- v15.4: angka utama di halaman menjadi persentase penuh, tinggi air (cm) di bawahnya. Sinyal Wi-Fi tampil sebagai 4 bar: 4 = -60 dBm atau lebih baik, 3 = -61 sampai -70, 2 = -71 sampai -80, 1 = di bawah -80. Bar merah berarti sinyal lemah. Pasang firmware baru lewat Update firmware.
- v15.3: indikator sinyal Wi-Fi di halaman utama. Kuat: -60 dBm atau lebih baik. Cukup: -61 sampai -70. Lemah: di bawah -70. Pasang firmware baru lewat Update firmware.
- v15.2: snooze (bawaan bunyi 60 detik, jeda 2 menit), darurat cepat saat naik 1 cm di atas batas penuh (membatalkan jeda dan snooze), bip 2 kali tiap 10 detik saat hampir penuh (tombol jeda mematikannya). Atur di Pengaturan > Alarm. Pasang firmware baru lewat Update firmware.
- v15.1: penanda "Sedang mengisi" dari naiknya tinggi air. Muncul sekitar 30 detik setelah keran dibuka. Aliran sangat kecil (naik di bawah 1,6 cm per menit) tidak terbaca. Pasang firmware baru lewat Update firmware.
- v15.0: tampilan baru, skema buzzer 12V dengan 2N2222 dan dioda, rilis otomatis ke ApkSwift.
- v14: IP tetap otomatis 192.168.1.100 tanpa pengaturan router, ikon gerigi di halaman online untuk alamat server dan sandi, alamat server bawaan web.app disimpan di tools/server.txt.
- v13: pembacaan sensor realtime (reaksi kurang dari 1 detik) dan tahan gelombang, upload firmware dari aplikasi bisa, konfirmasi "alat menerima perintah" di halaman online.
- v12: server realtime memakai WebSocket (tanpa D1 dan tanpa menempel kode), server dipasang otomatis dari GitHub, jeda jarak jauh memberi bip tes, diagnosa sensor, pembacaan sensor dengan interupsi, tombol suara notifikasi di aplikasi.
- v11 dan sebelumnya: lihat riwayat commit.
- v16.9: pengaturan "Tinggi bak (skala penggaris)", bawaan 50 cm. Sensor boleh dipasang tinggi di tembok tanpa mengubah penggaris.
- v17.0: aplikasi Kotlin native, halaman disimpan di dalam APK. Alamat yang sudah diisi tetap terpakai.
- v17.1: isi pesan WhatsApp bisa diubah di Pengaturan, dan bot WhatsApp bisa dimatikan sendiri lewat tombol daya.
