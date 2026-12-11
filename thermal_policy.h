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

}  // namespace termoalerta
