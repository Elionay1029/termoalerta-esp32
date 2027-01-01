# TermoAlerta ESP32

Um monitor térmico didático em C++ para ESP32. No Wokwi, um potenciômetro representa a temperatura de um ambiente fictício: gire o controle, veja o LED reagir e acompanhe a mudança no monitor serial.

> Simulação de 15 a 50 °C. O potenciômetro não mede temperatura de verdade. Este projeto não é um dispositivo de segurança ou um sensor calibrado.

## O que o projeto demonstra

- **Firmware:** aquisição no ADC de 12 bits a cada 500 ms, sem bloquear o `loop()` com `delay()`.
- **Histerese:** o LED acende em 35 °C ou mais. Uma vez aceso, só apaga em 32 °C ou menos. Isso evita alternância rápida perto do limiar.
- **Leitura inválida:** valores do ADC fora de 0–4095 não são tratados como temperatura; o ensaio mantém o último estado válido do LED e registra o erro no serial.
- **Telemetria agregada:** a cada dez tentativas de leitura, publica contagens, mínimo, máximo e média em uma janela fixa, excluindo entradas inválidas.
- **Teste sem placa:** o mesmo `setup()`/`loop()` do firmware roda com um adaptador mínimo de Arduino para verificar entradas, saídas, eventos seriais e temporização.

## Demonstração no Wokwi

![Cinco amostras simuladas: LED acende a partir de 35 °C e apaga em 32 °C ou menos; a 33,4 °C mantém o estado anterior.](docs/histerese.svg)

A imagem ilustra as cinco primeiras leituras válidas do teste hospedeiro automatizado (ADC e temperatura simulados), sem representar medições ou captura do Wokwi.

1. Abra um novo [projeto ESP32 Arduino no Wokwi](https://wokwi.com/projects/new/esp32). Substitua o conteúdo de `sketch.ino` e `diagram.json` pelos arquivos deste repositório.
2. Adicione o arquivo `thermal_policy.h` no editor com o conteúdo daqui. Não é necessário incluir os arquivos de teste no simulador.
3. Inicie a simulação, abra o monitor serial e gire o potenciômetro: suba até 36 °C, volte a 34 °C e, por último, desça a 31 °C. O LED deve acender, permanecer aceso e apagar, nessa ordem.

| Leitura simulada | LED | Motivo |
|---|---|---|
| 31 °C ao iniciar | Apagado | Estado inicial normal |
| 36 °C | Aceso | Cruzou o limiar de entrada |
| 34 °C após 36 °C | Aceso | Está na faixa de retenção |
| 31 °C | Apagado | Abaixo do limiar de saída |
| 34 °C após 31 °C | Apagado | Ainda não atingiu o limiar de entrada |

### Ligações da simulação

| Componente | Ligação |
|---|---|
| Potenciômetro `SIG` | GPIO 34 |
| Potenciômetro `VCC` / `GND` | 3,3 V / GND |
| GPIO 23 | Resistor de 220 Ω → ânodo do LED |
| Cátodo do LED | GND |

O monitor serial usa 115200 baud e emite CSV sem cabeçalho: `tempo_ms,adc,temp_c,estado,evento`. Exemplo sintético:

~~~csv
0,1700,29.5,NORMAL,inicio
500,2500,36.4,ALERTA,mudanca
1000,2150,33.4,ALERTA,amostra
1500,1900,31.2,NORMAL,mudanca
~~~

Se o ADC retornar um valor fora do intervalo, o CSV mantém a temperatura vazia e registra `leitura_invalida`. Antes da primeira leitura válida, o estado é `INDEFINIDO` (LED inicialmente apagado); depois, conserva o último estado válido sem fingir que a temperatura foi medida. A cadência de 500 ms continua. Isso é um comportamento didático, não diagnóstico de falha física nem garantia de segurança.

### Resumo da telemetria

Após cada grupo de dez tentativas de leitura (cerca de cinco segundos em cadência regular), o monitor serial emite uma linha adicional:

`#resumo,tempo_ms,validas,invalidas,min_decic, max_decic,media_decic,validas_em_alerta` (sem espaços na saída).

Temperaturas do resumo são inteiros em décimos de grau; a média usa arredondamento ao décimo mais próximo. As entradas inválidas contam apenas em `invalidas`, não na média ou nos alertas; se todas forem inválidas, os campos mínimo, máximo e média ficam vazios. Exemplo sintético:

~~~csv
#resumo,4500,9,1,150,500,332,4
~~~

Os registros individuais mantêm as cinco colunas anteriores: filtre linhas iniciadas por `#resumo,` para análises desse formato. As janelas não se sobrepõem, não guardam histórico e não modificam o LED, a histerese nem o intervalo de leitura. Não há amostragem retroativa quando uma iteração atrasa.

## Testes locais

Com `g++` (ou outro compilador C++ compatível), Python 3 e shell POSIX:

~~~bash
sh tests/run.sh
~~~

A suíte compila o próprio sketch com avisos tratados como erros e verifica os dois limiares, retenção de estado, saturação/monotonicidade do ADC, LED, serial, intervalo de amostragem e comportamento quando `millis()` transborda. Verifica também o conteúdo completo do CSV, incluindo as cinco amostras ilustradas acima, e as transições do LED nos limites exatos de 35 °C e 32 °C, além de leituras inválidas no início e durante o alerta, recuperação e sintaxe JSON do circuito. Os testes também verificam resumos de janelas sucessivas, média, extremos, contagem de alertas, exclusão de inválidas, janela totalmente inválida e ausência de resumo antes da janela seguinte. A compilação hospedeira não substitui o teste com o núcleo Arduino-ESP32 nem com hardware.

## Como explicar em uma entrevista

O ADC fornece um número de 0 a 4095. O firmware mapeia esse número para décimos de grau na escala simulada. A regra térmica fica separada da placa: com um sensor real, troco a origem da temperatura, mas reaproveito a histerese e a suíte de testes. Usar dois limiares, em vez de um, evita que o LED pisque quando a leitura oscila perto de 35 °C.

Referência: [potenciômetro do Wokwi](https://docs.wokwi.com/parts/wokwi-potentiometer).
