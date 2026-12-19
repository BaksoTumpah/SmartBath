# Panduan SmartBath (versi 2, 20 Desember 2026)

Kerjakan berurutan. Centang tiap bagian sebelum lanjut. Nama menu di situs bisa sedikit berbeda jika tampilannya diperbarui.

## 0. Yang disiapkan
- Akun Google, akun GitHub, akun Cloudflare (semua paket gratis).
- File `smart-bathtub.zip` dan `build.yml`.
- Catatan rahasia di kertas: **KEY** (kata sandi alat) dan **VIEW** (kata sandi memantau). Buat dua yang berbeda, minimal 12 karakter.

## 1. Firebase (untuk notifikasi)
1. Buka console.firebase.google.com, **Create project**, beri nama `smart-bak`. Google Analytics boleh dimatikan.
2. Di halaman proyek tekan ikon Android (**Add app**).
3. Package name diisi persis: `id.smartbak.smartbak`
4. Unduh `google-services.json`. Jangan ganti namanya. Langkah sisanya boleh dilewati.
5. Ikon gerigi > **Project settings** > **Service accounts** > **Generate new private key**. File JSON ini RAHASIA. Simpan di HP, jangan diunggah ke GitHub.

## 2. Cloudflare (pengirim notifikasi dan pantauan online)
1. Buka dash.cloudflare.com dan daftar.
2. **Storage & Databases > D1 > Create**, nama `bak`.
3. **Workers & Pages > Create > Worker** (Hello World), nama `smart-bak`, **Deploy**.
4. **Edit code**: hapus semua, tempel seluruh isi `worker/worker.js` (ada di dalam ZIP), **Deploy**.
5. Worker > **Settings > Bindings > Add > D1 database**. Variable name: `DB` (huruf besar), pilih database `bak`.
6. **Settings > Variables and Secrets > Add**, tipe **Secret**, tiga kali:
   - `KEY` : kata sandi alat
   - `VIEW` : kata sandi memantau
   - `SA` : buka file private key dari langkah 1.5, salin SELURUH isinya
7. **Deploy** lagi. Salin alamatnya, misalnya `https://smart-bak.namamu.workers.dev` (tanpa / di akhir).
8. Cek: buka alamat itu di Chrome. Harus muncul "Smart Bathtub Online".

## 3. GitHub (membuat APK dan firmware)
Repo `BaksoTumpah/SmartBath` sudah berisi semua kode. Kamu hanya perlu:
1. Buka repo > **Settings > Secrets and variables > Actions > New repository secret**.
2. Name: `GOOGLE_SERVICES_JSON`. Secret: salin SELURUH isi `google-services.json` (dari langkah 1.4). **Add secret**.
3. Tab **Actions > build > Run workflow**. Tunggu centang hijau (belasan menit).
4. Hasilnya otomatis muncul di bagian **Releases > Versi terbaru**: `SmartBath.apk`, `firmware-merged.bin` (pemasangan PERTAMA lewat kabel), `firmware-ota.bin` (update tanpa kabel).
Repo ini publik, jadi JANGAN pernah mengunggah file private key (`SA`) ke sana, dan ganti PIN bawaan di langkah 7.

## 4. Rangkaian
Ikuti tabel di `README.md`. Hal wajib:
- Setel MT3608 ke 12 V **sebelum** buzzer disambung.
- Pin ECHO lewat pembagi 1k dan 2k.
- 10k dari GPIO5 ke 3V3.
- Semua GND disatukan.

## 5. Pemasangan pertama firmware
Pilih salah satu. File: `firmware-merged.bin`, alamat: `0x0`, chip: ESP32-C3.
- **Laptop (paling pasti):** buka espressif.github.io/esptool-js di Chrome, colok ESP32, Connect, isi alamat `0x0`, pilih file, Program.
- **HP:** kabel OTG dan aplikasi flasher yang mendukung ESP32-C3. Tidak semua aplikasi cocok.

Jika tidak terdeteksi: tahan tombol **BOOT** sambil mencolok. Setelah selesai, cabut lalu colok lagi.
Perhatian: file merged menghapus semua pengaturan tersimpan.

## 6. Sambungkan ke Wi-Fi rumah
1. HP sambung ke Wi-Fi `SmartBathtub-Setup` (Wi-Fi 2,4 GHz di rumah diperlukan).
2. Buka `192.168.4.1`, pilih Wi-Fi rumah, isi password, simpan.
3. Cari IP alat di daftar perangkat router, atau coba `bathtub.local`.
4. Di router, kunci IP itu (**DHCP reservation**).

## 7. Isi Pengaturan (tombol gerigi)
| Kolom | Isi |
|---|---|
| Dasar bak / penuh / siaga | 63 / 20 / 25 (ukur ulang bila sensor bukan di leher keran) |
| URL Worker | alamat dari 2.7 |
| Kunci alat | KEY |
| Hampir penuh | 25 |
| WhatsApp | boleh dikosongkan |
| PIN sekarang | 110610 |
| PIN baru | ganti dengan angka buatanmu |

Tekan **Simpan pengaturan**.

## 8. Aplikasi Android
1. Pasang `app-release.apk` (izinkan "sumber tidak dikenal").
2. Buka dengan internet aktif, izinkan notifikasi. Harus tertulis "Notifikasi aktif".
3. Ikon rantai: isi IP lokal dan alamat Worker.
4. Switch **Online**, masukkan VIEW.
5. Setelan HP > Aplikasi: baterai "tidak dibatasi".

## 9. Uji sebelum dipakai
- [ ] Tekan tombol saat diam: bip pendek.
- [ ] Naikkan air (atau dekatkan papan datar) ke jarak 25 cm: notifikasi "hampir penuh".
- [ ] Sampai 20 cm: buzzer bunyi dan notifikasi "penuh".
- [ ] Matikan data Wi-Fi HP (pakai seluler): mode Online tetap menampilkan air, tombol Jeda bekerja.
- [ ] Matikan router: buzzer dan tombol tetap normal.

## 10. Update berikutnya
1. Kode baru dari chat ini akan saya kirim ke repo. Kamu cukup **Run workflow** lagi.
2. Firmware: gerigi > Update firmware > pilih `firmware-ota.bin`. Pengaturan tetap tersimpan.
3. Jika panduan menyebut `worker.js` berubah: ulangi 2.4.
4. APK: pasang yang baru dari tombol **Unduh aplikasi SmartBath** di halaman alat, atau dari halaman Releases.

## 11. Jika bermasalah
| Gejala | Periksa |
|---|---|
| Actions merah | Buka langkah yang gagal, salin pesan errornya |
| Online: "Sandi salah"/minta sandi terus | Secret VIEW |
| Online: "Belum ada data" | URL Worker, KEY, internet rumah, binding DB |
| Tidak ada notifikasi | Secret SA, izin notifikasi, nama paket di Firebase |
| Upload OTA gagal | PIN, file ota (bukan merged), bak tidak penuh |
| Sensor bermasalah | Kabel TRIG/ECHO dan pembagi tegangan |

## Riwayat perubahan
- v1: panduan pertama.
- v2: nama aplikasi SmartBath, ikon, tombol unduh aplikasi di halaman alat, hasil build otomatis masuk Releases, google-services.json lewat GitHub Secret.
