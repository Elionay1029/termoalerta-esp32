#pragma once

namespace termoalerta {

// Décimos de grau para não depender do arredondamento de ponto flutuante.
constexpr int kEnterAlert = 350;
constexpr int kLeaveAlert = 320;

inline int adcToDeciCelsius(int adc) {
  const int bounded = adc < 0 ? 0 : (adc > 4095 ? 4095 : adc);
  return 150 + (bounded * 350L + 2047) / 4095;
}

class ThermalPolicy {
 public:
  bool update(int deciCelsius) {
    if (deciCelsius >= kEnterAlert) alert_ = true;
    else if (deciCelsius <= kLeaveAlert) alert_ = false;
    return alert_;
  }

 private:
  bool alert_ = false;
};

// Fixed, non-overlapping windows of ten actual ADC attempts; no dynamic allocation.
class SampleWindow {
 public:
  bool add(int deciCelsius, bool valid, bool alert) {
    ++attempts;
    if (valid) {
      if (validCount == 0 || deciCelsius < min) min = deciCelsius;
      if (validCount == 0 || deciCelsius > max) max = deciCelsius;
      ++validCount;
      sum += deciCelsius;
      if (alert) ++alertCount;
    }
    return attempts == 10;
  }

  int mean() const { return validCount ? (sum + validCount / 2) / validCount : 0; }

  int attempts = 0;
  int validCount = 0;
  int alertCount = 0;
  int min = 0;
  int max = 0;

 private:
  int sum = 0;
};

}  // namespace termoalerta
