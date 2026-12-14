# Sync Light TV dengan ESP32 (v0.1)

LED strip di belakang TV mengikuti warna tepi gambar, seperti Fancy Sync Box
di video referensi. ESP32 menggerakkan strip; warna gambar dibaca perangkat
lain, karena ESP32 (klasik/S3) tidak punya input HDMI.

## Arsitektur yang persis seperti video

```
Sumber HDMI (STB / Google TV / konsol / PC)
        |
  HDMI splitter 1x2 (output 2 bisa downscale ke 1080p)
        |----------------> TV (gambar asli, tanpa delay)
        |
  USB HDMI capture MS2130
        |
  RK3588 / Raspberry Pi / PC  ->  HyperHDR (sampling tepi gambar)
        |  WiFi, protokol DDP UDP 4048
  ESP32 (sketch ini, atau firmware WLED)
        |
  WS2812B / SK6812 strip mengelilingi belakang TV
```

Alternatif:
- **PC sebagai sumber**: HyperHDR menangkap layar PC langsung,
  splitter + capture tidak perlu.
- **Aplikasi bawaan TV** (Netflix/Vidio dari TV-nya sendiri): tidak ada
  sinyal HDMI yang bisa dibaca. Solusinya menonton lewat STB/Google TV
  eksternal (masuk jalur di atas), atau kamera menghadap TV seperti Govee
  (warna dan latency lebih buruk). Produk aslinya pun mensyaratkan
  perangkat HDMI eksternal.
- **Konten DRM/HDCP**: splitter + capture generik bisa menampilkan hitam
  untuk Netflix/Disney+ dsb. Uji dulu dengan sumber yang dipakai;
  jangan beli semua part sebelum jalur ini terbukti di setup sendiri.

## Part

| Part | Catatan |
|---|---|
| ESP32 DevKit | penerima DDP + penggerak strip |
| Strip WS2812B 60 LED/m, 5 V | SK6812 RGBW lebih bagus putihnya, tapi firmware ini RGB |
| PSU 5 V terpisah | lihat hitungan arus di bawah |
| 74AHCT125 | level shifter data 3,3 V -> 5 V |
| Resistor 330 ohm | seri di jalur data |
| Kapasitor 1000 uF / 6,3 V+ | di input strip |
| HDMI splitter 1x2 | output 2 downscale; untuk jalur HDMI |
| USB capture MS2130 | untuk jalur HDMI |
| RK3588 / Pi / PC | menjalankan HyperHDR |

Perkiraan LED 60/m mengelilingi 4 sisi: TV 43" ±180 LED, 55" ±232 LED,
65" ±272 LED. Arus teori penuh 60 mA/LED (putih maksimum) — 232 LED =
13,9 A. Di praktiknya brightness dibatasi (sketch: 160/255) dan warna film
jarang putih penuh; PSU 5 V 10 A dengan injeksi daya di dua ujung strip
adalah titik awal yang masuk akal untuk 55". GND PSU, ESP32, dan strip
wajib disatukan. Jangan memberi daya strip dari pin 5 V ESP32.

## Firmware

`SyncLightESP32/SyncLightESP32.ino` — penerima DDP UDP 4048, smoothing,
fade-out bila paket berhenti, pola tes merah/hijau/biru saat boot.
Ganti `WIFI_SSID`/`WIFI_PASS` dan `NUM_LEDS` sebelum flash. Bila WiFi
gagal, ESP32 membuka AP `SyncLight-Setup` (password `synclight`) dan
menerima DDP di 192.168.4.1 untuk pengujian.

Untuk pemakaian harian, firmware WLED di ESP32 yang sama juga menerima
DDP dari HyperHDR dan punya efek/OTA/web UI; sketch ini versi minimal
yang bisa diubah sendiri.

Urutan LED: mulai pojok kiri-atas dilihat dari depan TV, searah jarum jam.

## Uji tanpa HyperHDR

```
python tools/send_edges.py --host <IP-ESP32> --test
python tools/send_edges.py --host <IP-ESP32> --screen --fps 30   # Windows
python tools/send_edges.py --host <IP-ESP32> --image gambar.jpg
```

Jumlah LED per sisi: `--top 48 --right 24 --bottom 48 --left 24`
(total harus sama dengan `NUM_LEDS`).

## Keputusan sumber: HDMI eksternal (14 Des 2026)

- **STB/konsol output 1080p**: splitter mirror 1x2 biasa cukup,
  capture MS2130 menerima 1080p60 langsung.
- **Output 4K60/HDR**: splitter WAJIB punya downscaler di output 2
  (4K60 -> 1080p60) + EDID copy dari TV, contoh kelas Ezcoo EZ-SP12H2.
  MS2130 hanya HDMI 1.4 / maks 4K30, jadi 4K60 langsung ke capture
  akan hitam. TV tetap dapat sinyal asli dari output 1.
- **Host HyperHDR**: uji pertama di PC Windows (paling gampang);
  RK3588 Ubuntu vendor lama belum tentu cocok dengan paket aarch64
  HyperHDR terbaru (glibc/Qt), jadi itu tahap kedua setelah terbukti.
- Urutan beli yang aman: capture + splitter dulu, uji gambar capture
  di PC (OBS/HyperHDR preview) dengan konten yang biasa ditonton
  (termasuk yang ber-DRM). Kalau preview hitam, berhenti di situ,
  strip dan PSU belum terlanjur dibeli.

## Jalur utama baru: APK di Android Box (14 Des 2026)

Tanpa splitter/capture/HyperHDR. APK `SyncLightBox-v0.1.apk` diinstall
di Android Box (STB), menangkap layar dengan MediaProjection 320x180
~30 fps, menyampling warna tepi, dan menyediakan server UDP port 4049.

ESP32/ESP8266 punya setting alamat STB (IP:port):
- Halaman web `http://<IP-ESP>/` : WiFi SSID/password, IP STB, port STB
  (bawaan 4049), jumlah LED, brightness. Tersimpan di NVS (ESP32) /
  EEPROM (ESP8266), tetap setelah mati listrik.
- Pertama kali / WiFi gagal: AP `SyncLight-Setup` (password `synclight`),
  buka `http://192.168.4.1/`.
- Serial: `set stb 192.168.1.10:4049`, `set wifi SSID PASS`, `show`, `reboot`.
- ESP mengirim `SYNCLIGHT_HELLO` ke IP:port STB tiap 2 detik; APK
  mendaftarkan IP ESP dan mengirim frame DDP ke UDP 4048 di ESP.
- Pin data strip: ESP32 GPIO13, ESP8266 NodeMCU D5 (GPIO14).

Alamat IP:port STB tampil di layar aplikasi SyncLight Box di TV.

Batasan jujur jalur APK:
- Konten DRM/terproteksi (Netflix, Disney+, sebagian Vidio) bisa hitam
  di hasil tangkapan layar -> LED mati/redup saat konten itu diputar.
  Aplikasi biasa, YouTube, siaran TV dari STB umumnya tertangkap.
- Tiap STB reboot, aplikasi harus dibuka dan izin tangkap layar
  disetujui sekali (aturan Android, tidak bisa dilewati APK biasa).
- Yang ditangkap hanya layar STB itu sendiri, bukan sumber HDMI lain.

## Alternatif KL25Z USB HID (14 Des 2026)
APK v0.2 juga mendeteksi FRDM-KL25Z sebagai USB HID vendor
(VID 15A2/PID A010 "KL25Z SyncLight") yang dicolok langsung ke USB
Android Box — tanpa WiFi. Firmware + skema di `kl25z-synclight/`.
Frame dikirim ke KL25Z dan/atau ESP32/ESP8266, mana yang terhubung.

## Tes LED internal KL25Z (14 Des 2026)
APK v0.3 + firmware KL25Z v0.2: LED RGB internal KL25Z menampilkan
warna satu posisi tepi TV yang dipilih di APK (slider posisi +
tombol sisi Atas/Kanan/Bawah/Kiri), untuk tes sebelum strip dipasang.
