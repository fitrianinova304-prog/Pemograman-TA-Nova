
#include <math.h>

const int MQ135Pin = A0;

const float RL = 10.0;      // kOhm
const float R0 = 48.283;    // kOhm
const float VCC = 5.0;

// Persamaan estimasi CO2
const float a = 110.7432567;
const float b = -2.856935538;

void setup()
{
    Serial.begin(9600);

    Serial.println("--------------------------------------------");
    Serial.println("ADC\tVRL\tRs\tRs/R0\tCO2(%)");
    Serial.println("--------------------------------------------");
}

void loop()
{
    int adc = analogRead(MQ135Pin);

    float VRL = adc * VCC / 1023.0;

    float Rs = RL * (VCC - VRL) / VRL;

    float ratio = Rs / R0;

    // Menghitung konsentrasi CO2 dalam ppm
    float ppm = a * pow(ratio, b);

    // Konversi ppm menjadi persen
    float persen = ppm / 10000.0;

    Serial.print(adc);
    Serial.print("\t");

    Serial.print(VRL, 3);
    Serial.print("\t");

    Serial.print(Rs, 2);
    Serial.print("\t");

    Serial.print(ratio, 3);
    Serial.print("\t");

    Serial.print(persen, 4);
    Serial.println(" %");

    delay(1000);
}
