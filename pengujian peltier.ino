
#include <DHT.h>

// ==========================================
// KONFIGURASI PIN
// ==========================================
#define DHTPIN 2
#define DHTTYPE DHT22
#define PELTIER_PIN 9

DHT dht(DHTPIN, DHTTYPE);

// ==========================================
// PARAMETER FUZZY
// ==========================================
const float SETPOINT = 7.0;

unsigned long waktuSebelumnya = 0;
const unsigned long interval = 5000;

// ==========================================
// FUNGSI MENENTUKAN HIMPUNAN FUZZY
// ==========================================
const char* himpunanFuzzy(float suhu) {
  if (suhu >= 20.0) {
    return "Sangat Panas";
  }
  else {
    return "Panas";
  }
}

// ==========================================
// FUNGSI MENENTUKAN PWM
// METODE SUGENO DENGAN KELUARAN SINGLETON
// ==========================================
int fuzzyPWM(float error) {
  if (error <= 0.0) {
    return 0;
  }
  else if (error <= 2.0) {
    return 80;
  }
  else if (error <= 5.0) {
    return 160;
  }
  else {
    return 255;
  }
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(PELTIER_PIN, OUTPUT);
  analogWrite(PELTIER_PIN, 0);

  Serial.println();
  Serial.println("Tabel 4.4 Hasil Pengujian Logika Fuzzy");
  Serial.println("Setpoint Suhu = 7 C");
  Serial.println("---------------------------------------------------------------");
  Serial.println("Suhu (C)\tHimpunan Fuzzy\tError (C)\tPWM\tDuty Cycle (%)");
  Serial.println("---------------------------------------------------------------");
}

// ==========================================
// LOOP
// ==========================================
void loop() {
  unsigned long waktuSekarang = millis();

  if (waktuSekarang - waktuSebelumnya >= interval) {
    waktuSebelumnya = waktuSekarang;

    float suhu = dht.readTemperature();

    // Memeriksa pembacaan sensor
    if (isnan(suhu)) {
      analogWrite(PELTIER_PIN, 0);
      Serial.println("Error: DHT22 gagal dibaca");
      return;
    }

    // Menghitung error suhu terhadap setpoint 7 C
    float error = suhu - SETPOINT;

    // Menentukan himpunan fuzzy
    const char* kategori = himpunanFuzzy(suhu);

    // Menentukan keluaran PWM
    int pwm = fuzzyPWM(error);

    // Menghitung duty cycle dalam persen
    float dutyCycle = (pwm / 255.0) * 100.0;

    // Mengendalikan MOSFET Peltier
    analogWrite(PELTIER_PIN, pwm);

    // ======================================
    // MENAMPILKAN DATA SERIAL MONITOR
    // ======================================
    Serial.print(suhu, 1);
    Serial.print("\t\t");

    Serial.print(kategori);
    Serial.print("\t");

    Serial.print(error, 1);
    Serial.print("\t\t");

    Serial.print(pwm);
    Serial.print("\t");

    Serial.println(dutyCycle, 0);
  }
}
