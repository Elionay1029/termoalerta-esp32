#include <Arduino.h>
#include "thermal_policy.h"

namespace {
constexpr int kSensorPin = 34;
constexpr int kStatusLed = 23;
constexpr unsigned long kSampleMs = 500;
termoalerta::ThermalPolicy policy;
unsigned long nextReference = 0;
bool firstSample = true;
bool previousAlert = false;
}

void setup() {
  pinMode(kSensorPin, INPUT);
  pinMode(kStatusLed, OUTPUT);
  digitalWrite(kStatusLed, LOW);
  analogReadResolution(12);
  Serial.begin(115200);
}

void loop() {
  const auto now = millis();
  if (!firstSample && now - nextReference < kSampleMs) return;
  nextReference = now;

  const int adc = analogRead(kSensorPin);
  const int temp = termoalerta::adcToDeciCelsius(adc);
  const bool alert = policy.update(temp);
  digitalWrite(kStatusLed, alert ? HIGH : LOW);
  const bool transition = !firstSample && alert != previousAlert;

  Serial.printf("%lu,%d,%d.%d,%s,%s\n", now, adc, temp / 10, temp % 10,
                alert ? "ALERTA" : "NORMAL",
                firstSample ? "inicio" : (transition ? "mudanca" : "amostra"));
  firstSample = false;
  previousAlert = alert;
}
