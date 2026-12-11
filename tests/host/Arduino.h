#pragma once

constexpr int INPUT = 0;
constexpr int OUTPUT = 1;
constexpr int LOW = 0;
constexpr int HIGH = 1;

void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
void analogReadResolution(int bits);
int analogRead(int pin);
unsigned long millis();

struct SerialStub {
  void begin(int baud);
  int printf(const char* format, ...);
};
extern SerialStub Serial;
