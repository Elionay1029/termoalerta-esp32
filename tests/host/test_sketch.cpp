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
static std::string lastSummary;
static int summaryCount = 0;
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
  if (std::string(line).find("#resumo,") == 0) {
    lastSummary = line;
    ++summaryCount;
  } else {
    lastLine = line;
  }
  return n;
}

static void sample(unsigned long timestamp, int adc, int expectedLed,
                   const std::string& expectedLine) {
  clockMs = timestamp;
  inputAdc = adc;
  const auto before = readCount;
  loop();
  assert(readCount == before + 1);
  assert(led == expectedLed);
  assert(lastLine == expectedLine + "\n");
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
  // A failed first read does not invent a temperature or skip the sample interval.
  sample(ULONG_MAX - 499, -1, LOW,
         std::to_string(ULONG_MAX - 499) + ",-1,,INDEFINIDO,leitura_invalida");
  clockMs = ULONG_MAX - 1;
  loop();
  assert(readCount == 1 && led == LOW);
  sample(0, 1700, LOW, "0,1700,29.5,NORMAL,inicio");
  clockMs = 499;
  inputAdc = 4095;
  loop();
  assert(readCount == 2 && led == LOW);
  sample(500, 2500, HIGH, "500,2500,36.4,ALERTA,mudanca");
  sample(1000, 2150, HIGH, "1000,2150,33.4,ALERTA,amostra");
  sample(1500, 1900, LOW, "1500,1900,31.2,NORMAL,mudanca");
  sample(2000, 2150, LOW, "2000,2150,33.4,NORMAL,amostra");
  sample(ULONG_MAX - 199, 4095, HIGH,
         std::to_string(ULONG_MAX - 199) + ",4095,50.0,ALERTA,mudanca");
  clockMs = 299;
  loop();
  assert(readCount == 7 && led == HIGH);
  sample(300, 0, LOW, "300,0,15.0,NORMAL,mudanca");

  // Limites exatos através do firmware real (ADC -> temperatura -> LED -> CSV).
  sample(800, 2323, LOW, "800,2323,34.9,NORMAL,amostra");
  sample(1300, 2335, HIGH, "1300,2335,35.0,ALERTA,mudanca");
  assert(summaryCount == 1 && lastSummary == "#resumo,1300,9,1,150,500,332,4\n");
  sample(1800, 2323, HIGH, "1800,2323,34.9,ALERTA,amostra");
  sample(2300, 1995, HIGH, "2300,1995,32.1,ALERTA,amostra");
  sample(2800, 1984, LOW, "2800,1984,32.0,NORMAL,mudanca");
  sample(3300, 1995, LOW, "3300,1995,32.1,NORMAL,amostra");

  // Invalid ADC samples are diagnostics, not valid extreme temperatures.
  sample(3800, -1, LOW, "3800,-1,,NORMAL,leitura_invalida");
  sample(4300, 2500, HIGH, "4300,2500,36.4,ALERTA,mudanca");
  sample(4800, -1, HIGH, "4800,-1,,ALERTA,leitura_invalida");
  const int afterInvalid = readCount;
  clockMs = 5299;
  loop();
  assert(readCount == afterInvalid && led == HIGH);
  sample(5300, 4096, HIGH, "5300,4096,,ALERTA,leitura_invalida");
  sample(5800, 2150, HIGH, "5800,2150,33.4,ALERTA,amostra");
  sample(6300, 1900, LOW, "6300,1900,31.2,NORMAL,mudanca");

  assert(summaryCount == 2 && lastSummary == "#resumo,6300,7,3,312,364,332,4\n");
  for (unsigned long t = 6800; t <= 11300; t += 500)
    sample(t, -1, LOW, std::to_string(t) + ",-1,,NORMAL,leitura_invalida");
  assert(summaryCount == 3 && lastSummary == "#resumo,11300,0,10,,,,0\n");
  sample(11800, 4095, HIGH, "11800,4095,50.0,ALERTA,mudanca");
  assert(summaryCount == 3);
  std::puts("OK: conversao ADC, histerese, setup/loop, LED, log, cadencia, rollover, CSV exato, limiares e tratamento de leituras invalidas no sketch.");
}
