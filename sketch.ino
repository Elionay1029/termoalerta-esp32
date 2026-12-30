#include <Arduino.h>
#include "thermal_policy.h"

namespace {
constexpr int kSensorPin = 34;
constexpr int kStatusLed = 23;
constexpr unsigned long kSampleMs = 500;
termoalerta::ThermalPolicy policy;
unsigned long nextReference = 0;
bool firstSample = true;
bool hasValidSample = false;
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

  firstSample = false;
  const int adc = analogRead(kSensorPin);
  if (adc < 0 || adc > 4095) {
    // An invalid input is not a temperature. Keep the last valid LED state.
    const char* state = !hasValidSample ? "INDEFINIDO" :
                        (previousAlert ? "ALERTA" : "NORMAL");
    Serial.printf("%lu,%d,,%s,leitura_invalida\n", now, adc, state);
    return;
  }
  const int temp = termoalerta::adcToDeciCelsius(adc);
  const bool alert = policy.update(temp);
  digitalWrite(kStatusLed, alert ? HIGH : LOW);
  const bool transition = hasValidSample && alert != previousAlert;

  Serial.printf("%lu,%d,%d.%d,%s,%s\n", now, adc, temp / 10, temp % 10,
                alert ? "ALERTA" : "NORMAL",
                !hasValidSample ? "inicio" : (transition ? "mudanca" : "amostra"));
  hasValidSample = true;
  previousAlert = alert;
}
