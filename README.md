# Smart Bathtub
Gambar skema: hardware/skema.svg dan hardware/skema.png

## Wiring
| Bagian | Sambungan |
|---|---|
| HC-SR04 VCC / GND | 5V / GND |
| TRIG | GPIO6 |
| ECHO | 1k ke GPIO7, lalu GPIO7 2k ke GND (wajib) |
| Buzzer (+) | OUT+ MT3608 (setel 12V sebelum disambung) |
| Buzzer (-) | Kolektor 2N2222, emitor ke GND |
| Dioda 1N4148 | Sejajar buzzer, garis ke +12V |
| Basis transistor | GPIO4 lewat 1k, plus 10k ke GND |
| Tombol | GPIO5 ke GND |
| LED | GPIO10, 330 ohm, GND |
| Paku A (bawah, opsional) | GPIO3 lewat 1k |
| Paku B (batas penuh, opsional) | GPIO1 lewat 1k, plus 10k dari GPIO1 ke GND |

## Pasang
1. Buka folder di VS Code + PlatformIO, lalu Upload (PIN bawaan 110610, ganti di Pengaturan).
2. Sambungkan HP ke "SmartBathtub-Setup", buka 192.168.4.1, isi Wi-Fi.
3. Buka http://bathtub.local atau IP ESP32 (lihat daftar perangkat di router).
4. Di Pengaturan isi jarak, token Fonnte, ID grup, dan PIN.

Tombol: tekan = jeda saat berbunyi, bangunkan saat tidur, atau bip tes. Tahan 5 detik (bisa diatur 2-9) lalu lepas = tidur. Tahan 10 detik = ganti Wi-Fi.

## Uji
Dekatkan papan datar ke sensor sampai di bawah jarak penuh: buzzer bunyi, satu pesan WA terkirim.
Matikan router: buzzer dan tombol harus tetap normal.

Jika dashboard.html diubah, jalankan `python3 tools/gen.py`.

Deep sleep: pasang resistor 10k dari GPIO5 ke 3V3. Jika upload USB gagal, tahan tombol BOOT saat mencolok.
