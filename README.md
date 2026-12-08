# Lampu Tidur Anak + Suara Hujan — ESP32 + DFPlayer Mini

Anak susah tidur karena lampu kamar menyala terang semalaman? Alat ini
meredupkan lampu hangat pelan-pelan selama 20 menit sambil memutar suara
hujan dari DFPlayer Mini — volumenya ikut mengecil sampai hening. Anak
tertidur tanpa sadar, kamar gelap dan tenang sampai pagi. Tekan tombol
lagi kapan saja untuk membatalkan rutinitas.

Video penjelasan (60 detik):
https://www.youtube.com/shorts/tt8VO9dLhds

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| DFPlayer Mini | Pemutar MP3 (kartu microSD) |
| Speaker 3W 4Ω | Suara hujan |
| LED hangat | Lampu tidur, diredupkan lewat PWM |
| Resistor 220 Ω | Seri dengan LED hangat |
| Tombol | Mulai / batalkan rutinitas (INPUT_PULLUP) |
| Adaptor 5V 2A | Catu daya ESP32 + DFPlayer |

## Wiring

| Dari | Ke |
|---|---|
| DFPlayer RX | ESP32 GPIO17 (TX2) |
| DFPlayer TX | ESP32 GPIO16 (RX2) |
| DFPlayer VCC | Rel 5V (adaptor 5V) |
| DFPlayer SPK+ / SPK- | Speaker 3W 4Ω |
| LED hangat (anoda) | ESP32 GPIO25, PWM (seri 220 Ω) |
| LED hangat (katoda) | GND |
| Tombol | ESP32 GPIO33 → GND |
| ESP32 VIN | Rel 5V (adaptor 5V) |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Kartu microSD DFPlayer (FAT32)

Buat folder `mp3`, isi file suara hujan bernama `001.mp3`. File MP3
suara hujan bebas — rekam sendiri atau unduh yang lisensinya bebas
(bukan dari rekaman komersial berhak cipta).

## Cara kerja

1. Tekan tombol: lampu hangat menyala penuh, DFPlayer memutar
   `mp3/001.mp3` (suara hujan) dengan volume 20.
2. Selama 20 menit, kecerahan lampu turun pelan dari 255 ke 0 dan
   volume hujan turun dari 20 ke 0 — keduanya diperbarui tiap detik
   berdasarkan `millis()` (non-blocking, tombol tetap responsif).
3. Begitu lampu padam, suara hujan berhenti sendiri. Anak sudah
   tertidur, kamar gelap dan tenang.
4. Tekan tombol saat rutinitas berjalan = batalkan (lampu padam,
   hujan berhenti). Tekan lagi = mulai dari awal.

## Konfigurasi (di awal sketch)

- `DURASI_REDUP_MENIT` (20) — lama lampu meredup dari penuh ke padam.
- `VOLUME_AWAL` (20) — volume suara hujan saat mulai (0–30).
- `FILE_HUJAN` (1) — file `mp3/001.mp3` di kartu microSD.
- `PWM_FREKUENSI_HZ` (5000) — frekuensi PWM LED, di atas jangkau dengar.
- `UPDATE_MS` (1000) — kecerahan + volume diperbarui tiap 1 detik.

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| DFRobotDFPlayerMini | 1.0.6 | DFPlayer Mini |

Library di atas juga tersedia sebagai ZIP di folder [`libraries/`](libraries/)
— install lewat Arduino IDE: Sketch → Include Library → Add .ZIP Library.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 LampuTidurAnakSuaraHujan
```

Terverifikasi 8 Des 2026: sketch 302.307 byte (23% flash),
RAM 23.460 byte (7%), ESP32 core 4.0.0.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
