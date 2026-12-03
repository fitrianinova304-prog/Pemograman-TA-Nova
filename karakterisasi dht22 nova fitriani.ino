#include <DHT.h>

#define DHTPIN 2
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();

  Serial.println("========================================");
  Serial.println("Waktu(menit)\tSuhu(C)\tKelembapan(%RH)");
  Serial.println("========================================");
}

void loop() {

  float suhu = dht.readTemperature();
  float rh   = dht.readHumidity();

  if (isnan(suhu) || isnan(rh)) {
    Serial.println("Gagal membaca DHT22");
    delay(60000);
    return;
  }

  unsigned long waktuMenit = millis() / 60000;

  Serial.print(waktuMenit);
  Serial.print("\t\t");

  Serial.print(suhu, 2);
  Serial.print("\t\t");

  Serial.println(rh, 2);

  delay(60000); // pembacaan setiap 1 menit
}