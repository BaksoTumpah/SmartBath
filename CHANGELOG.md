# Catatan versi

## 17.6

- Sensor paku (resistansi) di GPIO3 dan GPIO1 sebagai pendamping dan cadangan ultrasonik. Alarm bunyi jika salah satu membaca penuh.
- Jika hanya paku yang membaca penuh, alarm dijeda sesuai "Jeda otomatis".
- Pengaturan baru: pakai sensor paku, ambang, dan cek data paku 30 detik. Bawaan mati.

## 17.5

- Pengaturan terakhir diingat dan selalu diambil ulang dari alat (Lokal dan Online).
- Menyimpan hanya mengubah isian yang Anda ubah; perubahan dari perangkat lain tidak tertimpa.
- Tombol Simpan terkunci selama alat belum menjawab.

## 17.4

- Lapor sensor bermasalah ke aplikasi dan WhatsApp setelah dicek ulang selama 30 detik, sekali per gangguan.
- Mendeteksi pembacaan mustahil (air lebih tinggi dari bak), misalnya ada benda di bawah sensor.

## 17.3

- Perbaikan penting: di aplikasi Android, sebagian isian Pengaturan menampilkan nilai bawaan, bukan nilai dari alat.
- Tombol unduh aplikasi dipindah ke bagian atas di semua website; tidak tampil di dalam aplikasi.

## 17.2

- Perbaikan: di mode online, tombol "Matikan bot WhatsApp saja" tidak muncul di menu daya.

## 17.1

- Isi pesan bot WhatsApp bisa diganti di Pengaturan.
- Tombol daya: opsi mematikan bot WhatsApp saja.

## 17.0

- Aplikasi Android ditulis ulang dengan Kotlin: ukuran jauh lebih kecil, tetap untuk HP 64-bit dan 32-bit.
- Halaman tersimpan di dalam aplikasi: terbuka walau alat tidak tersambung.
- Perbaikan: di WebView atau browser lama, mode lokal tidak pernah meminta data dari alat.

## 16.9

- Pengaturan baru "Tinggi bak": penggaris mengikuti tinggi bak, tidak lagi ikut tinggi sensor.

## 16.8

- Tombol daya baru: matikan daya atau matikan buzzer saja, dengan konfirmasi dan PIN.
- Menyalakan kembali: tahan sensor sentuh 5 detik.

## 16.7

- Alarm dijeda otomatis jika air menetap atau turun.
- Batas overload (bawaan 47 cm): alarm hanya bisa dijeda manual.

## 16.6

- Benda yang lewat sebentar di bawah sensor tidak lagi mengirim notifikasi HP atau WhatsApp. Lama tunggu bisa diatur (bawaan 5 detik).

## 16.5

- Tombol jeda bisa diganti sensor sentuh TTP223. Dikenali otomatis saat alat dinyalakan.

## 16.4

- Halaman Online sekarang sama dengan Lokal: batas hampir penuh tampil.
- Pengaturan, diagnosa sensor, dan cari grup WhatsApp bisa dilakukan dari jauh dengan PIN.
- Firmware alat perlu ikut diperbarui.

## 16.3

- Perbaikan: format APK disesuaikan agar lebih mudah dipasang di HP lama. Ukuran unduhan juga lebih kecil.

## 16.2

- Perbaikan: aplikasi sekarang bisa dipasang di HP Android 32-bit. Satu APK untuk semua HP Android 7 ke atas.

## 16.1
- Pengingat WhatsApp di jam senyap jadi tiap 10 menit agar kuota hemat (perlu update firmware)

## 16.0
- Jam senyap di jam tidur: alarm sekali, lalu bip berkala dan pengingat WhatsApp serta notifikasi tiap 2 menit (perlu update firmware)

## 15.9
- Tampilan menyesuaikan laptop, tablet, dan TV

## 15.8
- Pantulan yang lebih jauh dari dasar bak diabaikan (perlu update firmware)
- Pesan WhatsApp berisi link untuk mematikan alarm
- Web bisa dipasang di layar utama sebagai SmartBath

## 15.7
- Angka ketinggian di dashboard tidak lagi jatuh ke 0% sesaat saat air bergelombang (gema jauh sesaat diabaikan). Alarm tidak berubah.

## 15.6
- Update firmware dan aplikasi satu tombol dari GitHub
- Pulih otomatis: restart jika program macet atau Wi-Fi lama putus (jeda bertahap)

## 15.5
- Tombol Bunyikan alarm di dashboard (perlu update firmware)
- Persen dan air bisa lebih dari 100% dengan label overload
- Keterangan status alarm
- Lokal tidak terjangkau: otomatis pindah ke Online

## 15.4
- Sinyal Wi-Fi jadi bar kecil tanpa teks
- Angka utama sekarang persentase penuh, tinggi air (cm) di bawahnya

## 15.3
- Indikator sinyal Wi-Fi alat (perlu update firmware)

## 15.2
- Snooze: alarm berhenti sebentar lalu mengulang jika tombol jeda tidak ditekan
- Alarm darurat lebih cepat jika air terus naik di atas batas penuh
- Bip dua kali saat hampir penuh
- Semua nilai bisa diatur di Pengaturan (perlu update firmware)

## 15.1
- Penanda "Sedang mengisi" atau "Tidak mengisi" tanpa sensor tambahan (perlu update firmware)

## 15.0
- Tampilan baru: bak keramik dengan penggaris ukur, gayung mengapung, angka tinggi air besar
- Halaman pengaturan, notifikasi, dan koneksi dirapikan, mode terang dan gelap
- Aplikasi: layar "alat tidak terjangkau", panel alamat baru, ikon baru
- Skema buzzer 12V dengan step-up MT3608 dan saklar transistor 2N2222
