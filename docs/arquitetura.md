# Arquitetura do TermoAlerta

O circuito demonstrado no Wokwi usa um potenciômetro como entrada fictícia.

```mermaid
flowchart LR
    A["Potenciômetro simulado — GPIO 34"] --> B["ADC 12 bits — 0 a 4095"]
    B --> C["Conversão — 15 a 50 °C simulados"]
    C --> D["ThermalPolicy — histerese"]
    D --> E["LED — GPIO 23"]
    D --> F["Log serial CSV — 115200 baud"]
    C --> H["SampleWindow — agregação de 10 tentativas"]
    D --> H
    H --> F
    G["millis() — intervalo mínimo de 500 ms"] --> B
```

A política guarda o estado anterior: entra em alerta a partir de 35 °C e retorna ao normal em 32 °C ou menos. Na faixa entre esses limites, mantém o estado anterior.

- `sketch.ino`: configura os pinos, controla a cadência e publica LED/log serial e resumo agregado; entradas fora do intervalo contam somente como inválidas.
- `thermal_policy.h`: conversão do ADC, histerese e janela de estatísticas independente do ambiente Arduino.
- `diagram.json`: ligações do circuito simulado.
- `tests/host/`: adaptador Arduino e verificação do firmware sem placa física.

A integração contínua executa `sh tests/run.sh`, compilando o próprio sketch no hospedeiro com avisos tratados como erros e validando o JSON do circuito. Não substitui a compilação no núcleo Arduino-ESP32 nem testes de hardware real. O potenciômetro não mede temperatura de verdade; o sistema não é um dispositivo de segurança.
