/*
 * Video YouTube (Short): https://www.youtube.com/shorts/tt8VO9dLhds
 * Channel: Sagalana — https://www.youtube.com/@sagalana8347
 */

// Lampu Tidur Anak + Suara Hujan — ESP32 + DFPlayer Mini + LED hangat
//
// Cara kerja:
//  - Tekan tombol sebelum tidur: lampu hangat menyala penuh, lalu meredup
//    pelan selama 20 menit sampai padam; bersamaan dengan itu DFPlayer Mini
//    memutar suara hujan dari kartu microSD, volumenya ikut mengecil
//    sedikit demi sedikit sampai hening.
//  - Anak tertidur ditemani cahaya yang makin redup dan suara hujan yang
//    makin pelan — tanpa lampu kamar menyala terang semalaman.
//  - Tekan tombol lagi saat rutinitas berjalan = batalkan (lampu padam,
//    suara hujan berhenti). Tekan lagi = mulai dari awal.
//  - Semua pewaktuan memakai millis() (non-blocking), jadi tombol tetap
//    responsif selama lampu meredup.
//
// Wiring:
//  - DFPlayer Mini : RX -> GPIO17 (TX2 ESP32), TX -> GPIO16 (RX2 ESP32),
//                    VCC -> VIN 5V, GND -> GND; speaker 3W 4 ohm ke
//                    pin SPK+ / SPK- DFPlayer; kartu microSD berisi
//                    file suara hujan di folder mp3 (mp3/001.mp3)
//  - LED hangat    : anoda -> GPIO25 (PWM) lewat resistor 220 ohm,
//                    katoda -> GND
//  - Tombol mulai/batal : GPIO33 -> GND (INPUT_PULLUP, aktif LOW)
//
// Library yang dibutuhkan (semua tersedia di Library Manager):
//  - DFRobotDFPlayerMini 1.0.6
// Compile: arduino-cli compile --fqbn esp32:esp32:esp32 LampuTidurAnakSuaraHujan

#include <DFRobotDFPlayerMini.h>

// ---------- KONFIGURASI ----------
#define PIN_TOMBOL 33        // tombol mulai/batal, INPUT_PULLUP, aktif LOW
#define PIN_LED 25           // LED hangat, PWM (ledc, core 4.x)
#define PIN_DFPLAYER_RX 16   // RX2 ESP32 <- TX DFPlayer Mini
#define PIN_DFPLAYER_TX 17   // TX2 ESP32 -> RX DFPlayer Mini

#define DURASI_REDUP_MENIT 20   // lampu meredup penuh ke padam dalam 20 menit
#define VOLUME_AWAL 20          // volume suara hujan saat mulai (0-30)
#define VOLUME_AKHIR 0          // volume saat lampu padam
#define KECERAHAN_AWAL 255      // kecerahan LED saat mulai (0-255)
#define FILE_HUJAN 1            // mp3/001.mp3 di kartu microSD

#define PWM_FREKUENSI_HZ 5000   // frekuensi PWM LED (di atas jangkau dengar)
#define PWM_RESOLUSI_BIT 8      // resolusi PWM 8 bit (0-255)
#define UPDATE_MS 1000          // kecerahan + volume diperbarui tiap 1 detik
#define DEBOUNCE_TOMBOL_MS 50   // anti bouncing tombol

// ---------- OBJEK ----------
DFRobotDFPlayerMini pemutarHujan;

// ---------- STATE ----------
bool rutinitasBerjalan = false;  // true selama lampu meredup + hujan bunyi
bool pemutarSiap = false;        // true bila DFPlayer Mini merespons
unsigned long rutinitasMulai = 0;
unsigned long updateTerakhir = 0;
unsigned long tombolTerakhir = 0;
int tombolDulu = HIGH;
int volumeSekarang = -1;  // -1 = belum pernah disetel

// Durasi total peredupan dalam milidetik.
unsigned long durasiRedupMs() {
  return (unsigned long)DURASI_REDUP_MENIT * 60UL * 1000UL;
}

// Kemajuan rutinitas 0.0 (baru mulai) sampai 1.0 (selesai).
float kemajuan() {
  float jalan = (float)(millis() - rutinitasMulai);
  float total = (float)durasiRedupMs();
  if (jalan >= total) return 1.0f;
  return jalan / total;
}

// Terapkan kecerahan LED + volume hujan sesuai kemajuan (0.0-1.0).
void terapkanRedup(float maju) {
  int kecerahan = (int)(KECERAHAN_AWAL * (1.0f - maju) + 0.5f);
  ledcWrite(PIN_LED, kecerahan);
  if (pemutarSiap) {
    int volume = (int)(VOLUME_AWAL +
                       (VOLUME_AKHIR - VOLUME_AWAL) * maju + 0.5f);
    if (volume != volumeSekarang) {
      volumeSekarang = volume;
      pemutarHujan.volume(volume);
    }
  }
}

// Matikan lampu + hentikan suara hujan, kembali ke keadaan diam.
void hentikanRutinitas() {
  rutinitasBerjalan = false;
  ledcWrite(PIN_LED, 0);
  if (pemutarSiap) {
    pemutarHujan.stop();
    volumeSekarang = -1;
  }
  Serial.println("Rutinitas berhenti. Lampu padam, hujan berhenti.");
}

// Mulai rutinitas tidur: lampu penuh, hujan diputar dari awal.
void mulaiRutinitas() {
  rutinitasBerjalan = true;
  rutinitasMulai = millis();
  updateTerakhir = 0;  // paksa update kecerahan + volume segera
  if (pemutarSiap) {
    pemutarHujan.playMp3Folder(FILE_HUJAN);
    volumeSekarang = -1;
  }
  terapkanRedup(0.0f);
  Serial.println("Rutinitas mulai. Lampu meredup 20 menit, hujan berbunyi.");
}

// Cek tombol (debounce): tekan = mulai bila diam, batal bila sedang jalan.
void cekTombol() {
  int tombol = digitalRead(PIN_TOMBOL);
  if (tombol == LOW && tombolDulu == HIGH &&
      millis() - tombolTerakhir > DEBOUNCE_TOMBOL_MS) {
    tombolTerakhir = millis();
    if (rutinitasBerjalan) {
      hentikanRutinitas();
    } else {
      mulaiRutinitas();
    }
  }
  tombolDulu = tombol;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOMBOL, INPUT_PULLUP);

  // LED hangat lewat PWM (API ledc core 4.x: ledcAttach pin + frekuensi).
  ledcAttach(PIN_LED, PWM_FREKUENSI_HZ, PWM_RESOLUSI_BIT);
  ledcWrite(PIN_LED, 0);

  // DFPlayer Mini di Serial2 (RX2/TX2), 9600 baud.
  Serial2.begin(9600, SERIAL_8N1, PIN_DFPLAYER_RX, PIN_DFPLAYER_TX);
  pemutarSiap = pemutarHujan.begin(Serial2);
  if (pemutarSiap) {
    Serial.println("DFPlayer Mini siap. File hujan: mp3/001.mp3.");
  } else {
    Serial.println("DFPlayer Mini tidak merespons. Cek wiring + kartu microSD.");
  }

  Serial.println("Lampu tidur siap. Tekan tombol untuk mulai.");
}

void loop() {
  cekTombol();

  if (!rutinitasBerjalan) return;

  // Rutinitas berjalan: perbarui redup tiap UPDATE_MS, selesai bila penuh.
  if (kemajuan() >= 1.0f) {
    hentikanRutinitas();
    Serial.println("Anak sudah tertidur. Kamar gelap dan tenang.");
    return;
  }
  if (millis() - updateTerakhir >= UPDATE_MS) {
    updateTerakhir = millis();
    terapkanRedup(kemajuan());
  }
}
