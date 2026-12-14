# KL25Z SyncLight v0.1 — USB HID LED strip

FRDM-KL25Z menjadi perangkat USB HID vendor untuk Android Box:
VID `0x15A2`, PID `0xA010`, produk "KL25Z SyncLight", report 64 byte
IN/OUT (interrupt endpoint, interval 1 ms). APK SyncLight Box v0.2
mendeteksinya lewat UsbManager (tombol "Cari KL25Z USB", izin USB
diminta sekali), lalu mengirim frame warna tepi layar.

## Flash
1. Colok kabel USB ke port **OpenSDA**, drag-and-drop
   `kl25z-synclight.bin` ke drive FRDM-KL25Z.
2. Cabut OpenSDA, colok kabel dari port **TARGET** KL25Z ke USB
   Android Box. Board ditenagai dari USB STB.
3. LED onboard: merah = belum USB, biru = configured,
   hijau kedip = frame warna mengalir.
4. Boot: strip pola merah-hijau-biru sekali (tes wiring).

## Rangkaian (lihat skema-synclight-kl25z.png)
- Data: PTD4 (header J1 pin 6 = D2) -> 74AHCT125 pin 2 (1A),
  pin 3 (1Y) -> resistor 330 ohm -> DIN strip WS2812B.
- 74AHCT125: pin 1 (1OE) ke GND, pin 14 VCC ke +5 V PSU,
  pin 7 GND. Pin tak terpakai: OE 4,10,13 ke VCC; input A 5,9,12 ke GND.
- Strip ditenagai PSU 5 V eksternal (fuse + kapasitor 1000 uF di
  pangkal strip, injeksi 5 V+GND di kedua ujung untuk strip panjang).
- GND PSU, GND strip, GND 74AHCT125, dan GND KL25Z (J2-14) disatukan.
- +5 V PSU JANGAN disambung ke pin 5 V KL25Z (board sudah ditenagai
  USB STB; menghindari backfeed).

## Protokol HID (report OUT 64 byte, host -> KL25Z)
- `0x01` frame chunk: [1]=seq, [2..3]=offset LE, [4]=panjang,
  [5]=flags (bit0=PUSH), [6..]=data RGB (maks 58 byte/report)
- `0x02` config: [1..2]=jumlah LED LE, [3]=brightness
- `0x03` tes pola, `0x04` semua mati
- Report IN: 'S','L',versi,configured,leds LE,hitung frame LE32

Firmware memakai stack USB mbed yang sama dengan HID joystick v62
yang terbukti enumerasi di board ini, clock PLL 48 MHz yang sama.
Driver WS2812B bit-bang PTD4; interrupt mati selama kirim frame
(~4,3 ms untuk 144 LED).

## Tes LED internal (firmware v0.2 + APK v0.3)
Sebelum strip dipasang, LED RGB internal KL25Z bisa menampilkan
warna satu posisi tepi TV untuk tes. Di APK: tombol
"LED Internal: ON/OFF", tombol sisi Atas/Kanan/Bawah/Kiri, dan
slider posisi yang bisa digeser sepanjang keliling TV
(label menunjukkan sisi + persen). Warna posisi itu dikirim APK
tiap frame (cmd HID 0x05); matikan mode untuk kembali ke LED status
(cmd 0x06). LED internal di-PWM software 8-bit via SysTick 50 us.
