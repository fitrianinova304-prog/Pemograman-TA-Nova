
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <math.h>

// ==========================================
// 1. KONFIGURASI PIN
// ==========================================

#define DHTPIN       2
#define DHTTYPE      DHT22
#define MQ135_PIN    A0
#define BUZZER_PIN   8
#define PELTIER_PIN  9

// ==========================================
// 2. INISIALISASI KOMPONEN
// ==========================================

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==========================================
// 3. PARAMETER SISTEM
// ==========================================

const float SETPOINT = 7.0;

// Interval pembacaan 1 menit
const unsigned long INTERVAL = 60000UL;

unsigned long waktuSebelumnya = 0;
bool pembacaanPertama = true;

// ==========================================
// 4. PARAMETER MQ-135
// ==========================================

const float RL_KOHM = 10.0;
const float RO_KOHM = 48.283;

const float KOEF_A = 110.7432567;
const float KOEF_B = -2.856935538;

// ==========================================
// 5. BATAS BUZZER CO2
// ==========================================

const float BATAS_BUZZER = 0.12;

// ==========================================
// 6. FUNGSI MENGHITUNG CO2 (%)
// ==========================================

float hitungPersen(int adc) {

  if (adc <= 0 || adc >= 1023) {
    return NAN;
  }

  float tegangan = adc * (5.0 / 1023.0);

  if (tegangan <= 0.0 || tegangan >= 5.0) {
    return NAN;
  }

  float RS = RL_KOHM * (5.0 - tegangan) / tegangan;

  float rasio = RS / RO_KOHM;

  if (rasio <= 0.0) {
    return NAN;
  }

  float ppm = KOEF_A * pow(rasio, KOEF_B);

  float persen = ppm / 10000.0;

  return persen;
}

// ==========================================
// 7. FUNGSI FUZZY PWM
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
// 8. SETUP
// ==========================================

void setup() {

  Serial.begin(9600);

  dht.begin();

  lcd.init();
  lcd.backlight();

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PELTIER_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  analogWrite(PELTIER_PIN, 0);

  // Tampilan awal LCD
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Vegetable Box");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(2000);

  lcd.clear();

  // Header data Serial
  Serial.println(
    "Waktu(s),"
    "Suhu(C),"
    "ADC_MQ135,"
    "CO2(%),"
    "Error(C),"
    "PWM,"
    "DutyCycle(%),"
    "Buzzer"
  );

  // Pembacaan pertama langsung dilakukan
  pembacaanPertama = true;
}

// ==========================================
// 9. LOOP
// ==========================================

void loop() {

  unsigned long sekarang = millis();

  // Pembacaan pertama langsung,
  // berikutnya setiap 1 menit

  if (
    pembacaanPertama ||
    (sekarang - waktuSebelumnya >= INTERVAL)
  ) {

    pembacaanPertama = false;
    waktuSebelumnya = sekarang;

    // ======================================
    // A. BACA SUHU DHT22
    // ======================================

    float suhu = dht.readTemperature();

    // ======================================
    // B. BACA SENSOR MQ-135
    // ======================================

    int adcGas = analogRead(MQ135_PIN);

    float gasPersen = hitungPersen(adcGas);

    // ======================================
    // C. CEK SENSOR DHT22
    // ======================================

    if (isnan(suhu)) {

      analogWrite(PELTIER_PIN, 0);
      digitalWrite(BUZZER_PIN, LOW);

      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print("Sensor DHT");

      lcd.setCursor(0, 1);
      lcd.print("ERROR");

      Serial.println(
        "ERROR,ERROR,ERROR,ERROR,ERROR,0,0,OFF"
      );

      return;
    }

    // ======================================
    // D. PERHITUNGAN ERROR
    // ======================================

    float error = suhu - SETPOINT;

    // ======================================
    // E. FUZZY PWM
    // ======================================

    int pwm = fuzzyPWM(error);

    // ======================================
    // F. DUTY CYCLE
    // ======================================

    float dutyCycle = (pwm / 255.0) * 100.0;

    // ======================================
    // G. KONTROL PELTIER
    // ======================================

    analogWrite(PELTIER_PIN, pwm);

    // ======================================
    // H. KONTROL BUZZER
    // ======================================

    bool alarmGas = false;

    if (!isnan(gasPersen)) {

      if (gasPersen >= BATAS_BUZZER) {
        alarmGas = true;
      }
    }

    if (alarmGas) {
      digitalWrite(BUZZER_PIN, HIGH);
    }

    else {
      digitalWrite(BUZZER_PIN, LOW);
    }

    // ======================================
    // I. WAKTU PENGUJIAN
    // ======================================

    float waktuDetik = millis() / 1000.0;

    // ======================================
    // J. KIRIM DATA KE PYTHON
    // ======================================

    Serial.print(waktuDetik, 0);
    Serial.print(",");

    Serial.print(suhu, 2);
    Serial.print(",");

    Serial.print(adcGas);
    Serial.print(",");

    if (isnan(gasPersen)) {
      Serial.print("ERROR");
    }

    else {
      Serial.print(gasPersen, 4);
    }

    Serial.print(",");

    Serial.print(error, 2);
    Serial.print(",");

    Serial.print(pwm);
    Serial.print(",");

    Serial.print(dutyCycle, 2);
    Serial.print(",");

    if (alarmGas) {
      Serial.println("ON");
    }

    else {
      Serial.println("OFF");
    }

    // ======================================
    // K. TAMPILAN LCD
    // ======================================

    lcd.clear();

    // Baris pertama: suhu
    lcd.setCursor(0, 0);

    lcd.print("Suhu:");
    lcd.print(suhu, 1);
    lcd.print((char)223);
    lcd.print("C");

    // Baris kedua: CO2 dan status
    lcd.setCursor(0, 1);

    lcd.print("CO2:");

    if (isnan(gasPersen)) {

      lcd.print("ERR");
    }

    else {

      lcd.print(gasPersen, 3);
      lcd.print("%");
    }

    if (alarmGas) {
      lcd.print("BUSUK");
    }

    else {
      lcd.print(" AMAN");
    }

  }
}
