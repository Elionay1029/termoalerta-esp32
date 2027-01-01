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
termoalerta::SampleWindow window;

void recordSample(unsigned long now, int temp, bool valid, bool alert) {
  if (!window.add(temp, valid, alert)) return;
  const int invalid = window.attempts - window.validCount;
  if (window.validCount == 0)
    Serial.printf("#resumo,%lu,0,%d,,,,0\n", now, invalid);
  else
    Serial.printf("#resumo,%lu,%d,%d,%d,%d,%d,%d\n", now, window.validCount,
                  invalid, window.min, window.max, window.mean(), window.alertCount);
  window = termoalerta::SampleWindow{};
}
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
    recordSample(now, 0, false, false);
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
  recordSample(now, temp, true, alert);
}
