# Panduan SmartBath (versi 11, 20 Desember 2026)

Untuk pemula. Kerjakan berurutan dari atas, jangan loncat. Nama menu situs bisa sedikit berbeda bila tampilannya diperbarui.

## Ringkasan: yang harus kamu kerjakan sendiri
1. Belanja komponen dan merakit (bagian 1 dan 2).
2. Buat akun Firebase dan Cloudflare, lalu isi (bagian 3 dan 4).
3. Satu kali di GitHub: buat secret (bagian 5). Setelah itu build berjalan OTOMATIS tiap ada perubahan kode.
4. Pasang firmware pertama kali lewat kabel (bagian 6), sambungkan Wi-Fi (bagian 7), isi Pengaturan (bagian 8).
5. Pasang aplikasi dan uji (bagian 9 dan 10).

Catat di kertas: **KEY** (kata sandi alat) dan **VIEW** (kata sandi memantau). Buat dua yang berbeda, minimal 12 karakter, jangan dibagikan.

## 1. Belanja
ESP32-C3 Super Mini, sensor HC-SR04 (yang biasa), buzzer aktif 12V, modul step-up MT3608, transistor S8050 atau 2N2222, resistor 100, 330, 1k (2 buah), 2k, 10k (2 buah), kapasitor 100nF dan 100uF, tombol tekan, LED (opsional), kabel 4 inti, charger USB 5V, kotak plastik.

## 2. Merakit
Ikuti gambar `hardware/skema.png` (ada di repo). Hal wajib:
- Setel MT3608 ke 12V pakai multimeter SEBELUM buzzer disambung.
- ECHO sensor lewat resistor 1k dan 2k seperti gambar.
- Resistor 10k dari GPIO5 ke 3V3.
- Semua GND disatukan.
- Letakkan sensor tegak lurus menghadap air, jauh dari aliran keran dan dinding.

### Versi sederhana: buzzer kecil 3V tanpa transistor
Buzzer aktif 3V 2 pin boleh disambung langsung: GPIO4 > resistor 100 ohm (boleh dilewati kalau terlalu pelan) > kaki (+) buzzer, kaki (-) ke GND. Tidak perlu MT3608 dan transistor. Syaratnya arus buzzer di bawah sekitar 20 mA (buzzer kecil umumnya aman). Jika suaranya lemah atau buzzernya besar, pakai transistor (S8050 atau 2N2222, bisa dicopot dari barang elektronik bekas atau dibeli murah), atau modul relay/MOSFET yang sudah berisi transistor.

## 3. Firebase (notifikasi)
1. Buka console.firebase.google.com, **Create project**, nama `smart-bak`. Analytics boleh dimatikan.
2. Tekan ikon Android. Package name ketik persis: `id.smartbak.smartbak`.
3. Unduh `google-services.json`. Jangan ganti namanya.
4. Gerigi > **Project settings > Service accounts > Generate new private key**. File JSON ini RAHASIA, simpan di HP, jangan diunggah ke GitHub.

## 4. Cloudflare (pengirim notifikasi dan pantauan online)
1. Daftar di dash.cloudflare.com.
2. **Storage & Databases > D1 > Create**, nama `bak`.
3. **Workers & Pages > Create > Worker**, nama `smart-bak`, **Deploy**.
4. **Edit code**: hapus semua, tempel isi `worker/worker.js` dari repo, **Deploy**.
5. Worker > **Settings > Bindings > Add > D1 database**. Variable name `DB` (huruf besar), pilih `bak`.
6. **Settings > Variables and Secrets > Add**, tipe **Secret**, tiga kali: `KEY`, `VIEW`, dan `SA` (salin SELURUH isi private key dari 3.4).
7. **Deploy** lagi. Salin alamatnya, misalnya `https://smart-bak.namamu.workers.dev` (tanpa / di akhir).
8. Tes: buka alamat itu di Chrome. Harus muncul "Smart Bathtub Online".
9. Cron: Worker > **Settings > Triggers > Cron Triggers > Add**, isi `*/5 * * * *`, simpan. Ini yang mengirim peringatan "server atau alat bermasalah" bila alat diam lebih dari 5 menit.

## 5. GitHub (sekali saja)
1. Buka repo `BaksoTumpah/SmartBath` > **Settings > Secrets and variables > Actions > New repository secret**.
2. Name `GOOGLE_SERVICES_JSON`, isi seluruh isi file dari 3.3. **Add secret**.
3. Tab **Actions**: build berjalan otomatis setiap ada perubahan kode, atau jalankan manual lewat **build > Run workflow**. Tunggu centang hijau (belasan menit).
4. Hasilnya ada di **Releases > Versi terbaru**: `SmartBath.apk` (HP 64-bit, hampir semua HP; kalau gagal terpasang coba `SmartBath-arm32.apk`), `firmware-merged.bin` (pemasangan pertama), `firmware-ota.bin` (update).
Repo ini publik: jangan pernah mengunggah private key, dan ganti PIN bawaan di bagian 8.

### 5b. Alamat smartbath.web.app (sekali saja)
Halaman online dipasang di Firebase Hosting dan membaca data dari Worker Cloudflare, jadi yang tampil di browser adalah `smartbath.web.app`.
1. Firebase Console > **Build > Hosting > Get started** (lewati langkah CLI) > **Add another site** > ID `smartbath`. Jika sudah dipakai orang lain, pilih nama lain dan ubah `"site"` di `firebase.json`.
2. console.cloud.google.com > pilih proyek yang sama > **IAM & Admin > IAM** > cari akun `firebase-adminsdk-…` > pensil > **Add another role** > `Firebase Hosting Admin` > Save.
3. GitHub > Settings > Secrets > New secret: `FIREBASE_SERVICE_ACCOUNT`, isi seluruh isi file private key dari 3.4 (aman karena disimpan terenkripsi sebagai secret, bukan di kode).
4. Tempel ulang `worker/worker.js` ke Cloudflare (4.4) lalu Deploy, supaya halaman web.app boleh membaca data.
5. Tab Actions: job **hosting** harus hijau. Buka `smartbath.web.app`, isi alamat Worker dan sandi VIEW.

## 6. Pasang firmware pertama kali (pakai kabel)
File: `firmware-merged.bin`, alamat `0x0`, chip ESP32-C3.
- Laptop (paling pasti): buka espressif.github.io/esptool-js di Chrome, colok ESP32, Connect, isi alamat `0x0`, pilih file, Program.
- HP: kabel OTG dan aplikasi flasher yang mendukung ESP32-C3 (tidak semua cocok).
Jika tidak terdeteksi, tahan tombol BOOT sambil mencolok. File ini menghapus pengaturan lama.

## 7. Sambungkan Wi-Fi rumah
1. HP sambung ke Wi-Fi `SmartBathtub-Setup`.
2. Buka `192.168.4.1`, pilih Wi-Fi rumah (2,4 GHz), isi password, simpan. Di sini hanya ada pengaturan Wi-Fi.
3. Cari IP alat di daftar perangkat router, atau coba `bathtub.local`. Kunci IP itu di router (DHCP reservation).

## 8. Pengaturan (tombol gerigi di halaman alat)
| Kolom | Isi |
|---|---|
| Tinggi sensor dari dasar | 63 (ukur dari dasar bak bagian dalam ke mata sensor) |
| Tinggi air saat penuh | 43 |
| Siaga lagi setelah turun | 5 |
| URL Worker | alamat dari 4.7 |
| Kunci alat | KEY |
| Peringatan hampir penuh (tinggi air) | 38 |
| Jenis buzzer | Aktif (bunyi putus-putus) atau Pasif (sirene niu-niu, butuh buzzer pasif) |
| Alamat unduh APK | biarkan bawaan |
| PIN sekarang | 110610 |
| PIN baru | angka buatanmu (4-8 digit) |
Tekan **Simpan pengaturan**. Tombol "Unduh aplikasi" hanya muncul di halaman alat lewat Wi-Fi rumah dan butuh internet.

## 9. Aplikasi Android
1. Pasang `SmartBath.apk` (izinkan "sumber tidak dikenal").
2. Buka dengan internet aktif, izinkan notifikasi. Harus tertulis "Notifikasi aktif".
3. Tombol rantai (pojok kanan bawah): isi IP lokal dan alamat Worker.
4. Tab **Lokal | Online** ada di bagian atas halaman hijau. Pilih **Online**, masukkan VIEW.
5. Setelan HP > Aplikasi > SmartBath > baterai: "tidak dibatasi".

## 10. Uji sebelum dipakai
- [ ] Tekan tombol saat diam: bip pendek.
- [ ] Jarak sensor 25 cm: notifikasi "hampir penuh".
- [ ] Jarak 20 cm: buzzer bunyi dan notifikasi "penuh".
- [ ] Pakai data seluler: mode Online tetap menampilkan air dan tombol Jeda bekerja.
- [ ] Matikan router: buzzer dan tombol tetap normal.

## 11. Update berikutnya
1. Kode baru dari chat akan dikirim ke repo, build jalan otomatis.
2. Firmware: gerigi > Update firmware > pilih `firmware-ota.bin`. Pengaturan tetap tersimpan.
3. Jika panduan menyebut `worker.js` berubah: ulangi 4.4.
4. APK: unduh yang baru dari Releases atau tombol unduh di halaman alat. Jika ditolak, hapus aplikasi lama dulu.

## 12. Jika bermasalah
| Gejala | Periksa |
|---|---|
| Actions merah | Log tersimpan di repo, cabang `buildlog-firmware` dan `buildlog-apk` (file log.txt). Salin isinya ke chat. Jika tertulis "GOOGLE_SERVICES_JSON belum dibuat": lakukan 5.2 |
| Online minta sandi terus | Secret VIEW |
| Online "Belum ada data" | URL Worker, KEY, binding DB, internet rumah |
| Tidak ada notifikasi | Secret SA, izin notifikasi, nama paket di Firebase |
| OTA gagal | PIN, pakai file ota (bukan merged), bak tidak penuh |
| Sensor bermasalah | Kabel TRIG/ECHO dan pembagi tegangan |

## Notifikasi di HP
| Kejadian | Syarat | Suara |
|---|---|---|
| Hampir penuh | Air mencapai tinggi peringatan selama 2 detik | Alarm |
| Penuh | Air mencapai batas penuh selama 2 detik | Alarm |
| Air habis | Tadinya ada air, lalu tinggi 3 cm atau kurang selama 10 detik | Biasa |
| Sensor bermasalah | Sensor tidak terbaca lebih dari 3 detik | Biasa |
| Server atau alat bermasalah | Tidak ada data dari alat lebih dari 5 menit (bukan saat tidur yang disengaja) | Biasa |
Saat alat deep sleep, notifikasi hampir penuh, habis, dan sensor tidak dikirim. Hanya penuh yang membangunkan alat. Jika Cloudflare atau Firebase sendiri mati, notifikasi tidak bisa dikirim, tapi buzzer di alat tetap bekerja.

Tombol **lonceng** di dashboard menampilkan riwayat notifikasi dan tombol **Kirim notifikasi tes**. Di halaman alat, riwayatnya sejak alat menyala. Di halaman online, riwayat 7 hari terakhir.

### Jika notifikasi masuk tapi senyap
1. Pasang APK terbaru (suara alarm sebelumnya terhapus saat aplikasi dikecilkan) dan tempel ulang `worker.js`. Buka aplikasi sekali setelah pemasangan.
2. Setelan HP > Aplikasi > SmartBath > Notifikasi: kategori **Alarm bak** harus menyala, dengan suara dan pop-up diizinkan.
3. Matikan mode jangan ganggu, dan atur baterai SmartBath ke "tidak dibatasi". Di Oppo, Xiaomi, dan Vivo, izinkan juga **mulai otomatis**.
4. Tekan lonceng > **Kirim notifikasi tes**.

## Kecepatan data online
Selama halaman online atau aplikasi (mode Online) terbuka, alat mengirim data tiap 1,5 detik dan halaman memperbarui tiap 2 detik. Di bagian atas tertulis umur datanya, misalnya "Online, data 2 detik lalu". Kalau tidak ada yang memantau, alat hanya mengirim tiap 15 detik supaya tidak panas dan hemat kuota. Saat bak penuh, tiap 3 detik.

## Suhu alat
Dashboard menampilkan suhu chip ESP32-C3. Angka ini biasanya 10-30 derajat di atas suhu ruang. Warna teks berubah dari biru (dingin) ke merah (panas). Mulai 70 derajat teks merah dengan peringatan, dan 85 derajat peringatan "sangat panas". Itu tanda perlu ventilasi atau jarak dari modul step-up.

## Riwayat perubahan
- v11: data online hampir realtime (1,5 detik saat dipantau), koneksi dipakai ulang, umur data ditampilkan.
- v10: tombol lonceng (riwayat notifikasi dan tes), perbaikan suara notifikasi (saluran baru bak_alarm2).
- v9: filter riak dan gelombang air, notifikasi hampir penuh, penuh, habis, sensor, dan server bermasalah.
- v8: aplikasi layar penuh, tab Lokal/Online masuk ke halaman, tanpa bar putih.
- v7: pengaturan memakai tinggi air dari dasar, halaman alat tidak lagi jatuh ke mode simulasi, suhu tidak membuat data rusak, pilihan buzzer pasif untuk sirene, label versi di dashboard.
- v6: APK diperkecil (per jenis prosesor + obfuscate), dari sekitar 49 MB.
- v5: suhu chip di dashboard dengan warna adaptif dan peringatan.
- v1: panduan pertama.
- v2: nama SmartBath, tombol unduh, hasil build masuk Releases.
- v3 (uji): firmware sudah berhasil dibangun di GitHub Actions; APK belum diuji karena menunggu secret.
- v4: buzzer kecil 3V tanpa transistor, halaman online sama dengan dashboard, alamat smartbath.web.app lewat Firebase Hosting.
- v3: skema di repo, ikon penggaris air, build otomatis tiap perubahan kode, tombol unduh disembunyikan di mode AP, langkah pemula lebih lengkap.
