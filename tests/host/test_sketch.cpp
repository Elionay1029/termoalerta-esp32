#include <Arduino.h>
#include "thermal_policy.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <climits>

void setup();
void loop();

static unsigned long clockMs = 0;
static int inputAdc = 0;
static int led = -1;
static int readCount = 0;
static int sensorMode = -1;
static int ledMode = -1;
static std::string lastLine;
SerialStub Serial;

void pinMode(int pin, int mode) {
  if (pin == 34) sensorMode = mode;
  else if (pin == 23) ledMode = mode;
  else assert(false);
}
void digitalWrite(int pin, int value) {
  assert(pin == 23);
  led = value;
}
void analogReadResolution(int bits) { assert(bits == 12); }
int analogRead(int pin) {
  assert(pin == 34);
  ++readCount;
  return inputAdc;
}
unsigned long millis() { return clockMs; }
void SerialStub::begin(int baud) { assert(baud == 115200); }
int SerialStub::printf(const char* format, ...) {
  char line[100];
  va_list args;
  va_start(args, format);
  const int n = std::vsnprintf(line, sizeof line, format, args);
  va_end(args);
  assert(n > 0 && n < static_cast<int>(sizeof line));
  lastLine = line;
  return n;
}

static void sample(unsigned long timestamp, int adc, int expectedLed,
                   const char* expectedSuffix) {
  clockMs = timestamp;
  inputAdc = adc;
  const auto before = readCount;
  loop();
  assert(readCount == before + 1);
  assert(led == expectedLed);
  assert(lastLine.find(expectedSuffix) != std::string::npos);
}

int main() {
  using termoalerta::adcToDeciCelsius;
  assert(adcToDeciCelsius(-1) == 150);
  assert(adcToDeciCelsius(0) == 150);
  assert(adcToDeciCelsius(4095) == 500);
  assert(adcToDeciCelsius(4096) == 500);
  for (int adc = 1; adc <= 4095; ++adc)
    assert(adcToDeciCelsius(adc) >= adcToDeciCelsius(adc - 1));

  termoalerta::ThermalPolicy local;
  assert(!local.update(349));
  assert(local.update(350));
  assert(local.update(349));
  assert(local.update(321));
  assert(!local.update(320));
  assert(!local.update(349));

  setup();
  assert(sensorMode == INPUT && ledMode == OUTPUT && led == LOW);
  sample(0, 1700, LOW, ",NORMAL,inicio");
  clockMs = 499;
  inputAdc = 4095;
  loop();
  assert(readCount == 1 && led == LOW);
  sample(500, 2500, HIGH, ",ALERTA,mudanca");
  sample(1000, 2150, HIGH, ",ALERTA,amostra");
  sample(1500, 1900, LOW, ",NORMAL,mudanca");
  sample(2000, 2150, LOW, ",NORMAL,amostra");
  sample(ULONG_MAX - 199, 4095, HIGH, ",ALERTA,mudanca");
  clockMs = 299;
  loop();
  assert(readCount == 6 && led == HIGH);
  sample(300, 0, LOW, ",NORMAL,mudanca");

  std::puts("OK: conversao ADC, histerese, setup/loop, LED, log, cadencia e rollover.");
}
