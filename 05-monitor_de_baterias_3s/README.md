# Monitor de Baterias 3S do EPS (PocketQube)

Esquemático e arquitetura de referência de um sistema de monitoramento de baterias (BMS) **3S Li-ion** (9,0 V – 12,6 V) voltado ao subsistema de potência (**EPS**) de um **PocketQube**, com comunicação I²C com o **OBDH** e foco em baixo consumo (~100 µA).

> **Status do projeto:** Esquemático em desenvolvimento no EasyEDA (em evolução a partir do projeto base). O layout da PCB e a validação em bancada estão previstos para as próximas etapas.

## Visão Geral da Arquitetura

O sistema mede individualmente três células de Li-ion em série (`BT1`–`BT3`) por meio de um *Analog Front-End* (AFE) dedicado, enquanto um microcontrolador de ultrabaixo consumo gerencia a aquisição periódica, aplica tratamento de falhas e expõe os dados ao OBDH como escravo I²C a 100 kHz.

- **Medição por célula:** AFE **BQ7692006PWR** (TI, TSSOP-20, endereço I²C `0x18`), com ADC de 14 bits calibrado de fábrica e configuração 3S (`VC3`, `VC4` e `VC2` interligados conforme aplicação para 3 células).
- **Microcontrolador:** **STM32L051C8T6** (Cortex-M0+, 3,3 V), utilizando dois barramentos I²C (mestre local para o AFE e escravo a 100 kHz para o OBDH), RTC para despertar do modo `STOP`, *watchdog* independente e interface SWD.
- **Confiabilidade e telemetria:** Leitura periódica a cada 500 ms (≥ 2 Hz), *retries*, sinalização de *flags* de estado, valor sentinela `0xFFFF` para leituras inválidas, `CRC-8` (polinômio `0x07`), contador de sequência e recuperação automática do AFE/barramento.

## Principais Requisitos e Decisões

| Requisito / Aspecto | Escolha / Diretriz |
| :--- | :--- |
| **Pack de baterias** | 3 células em série (3,0–4,2 V por célula; 9,0–12,6 V no pack) |
| **Precisão exigida** | Máximo de ±50 mV (atendido pelo BQ76920 com calibração de fábrica) |
| **Interface com OBDH** | I²C a 100 kHz (EPS como escravo; endereço sugerido `0x30`) |
| **Consumo estimado** | Da ordem de 100 µA (AFE em operação normal + MCU em `STOP` com *wake* a cada 500 ms) |
| **Filtros de entrada** | Resistores `Rc` / `Rf` de 100 Ω (1%) e capacitores `Cc` de 100 nF / `Cf` de 1 µF |

## Mapa de Registradores I²C (Interface com OBDH)

Leitura sequencial de até 12 bytes a partir do ponteiro de registrador definido pelo mestre (OBDH):

| Offset | Tamanho | Conteúdo |
| :--- | :--- | :--- |
| `0x00` | 1 B | ID / versão do firmware |
| `0x01` | 1 B | Status (`b0`: `AFE_OK`, `b1`: dado velho, `b2`: fora de faixa, `b3`: AFE reiniciado) |
| `0x02–0x07` | 3 × `uint16` (big-endian) | Tensões das células 1, 2 e 3 em mV (`0xFFFF` se inválida) |
| `0x08–0x09` | `uint16` | Soma do pack em mV (`0xFFFF` se alguma célula for inválida) |
| `0x0A` | 1 B | Contador de amostras |
| `0x0B` | 1 B | CRC-8 (polinômio `0x07`) sobre os bytes `0x00` a `0x0A` |

## Pontos a Confirmar na Montagem / PCB

- Conferir na tabela de versões do datasheet do BQ7692006 o comportamento/tensão do LDO `REGOUT` e o caminho de alimentação do `REGSRC` em relação ao `BAT` filtrado.
- Verificar o pulso de *boot* em `TS1` e o tempo de estabilização antes da primeira leitura (≥ 250 ms).
- Validar eventual corrente reversa em `SDA`/`SCL` (3,3 V) quando `REGOUT` estiver desabilitado.
- Alinhar com a equipe do OBDH o endereço I²C definitivo (`0x30`) e a localização dos resistores de *pull-up* no barramento do OBDH.

## Próximos Passos

- [ ] Finalizar revisão do esquemático no EasyEDA.
- [ ] Desenvolver o layout da PCB (SMD 0402/0603, roteamento de sinais I²C e malha de referência/alimentação).
- [ ] Montar protótipo e executar plano de testes em bancada (precisão por célula, teste de estresse I²C, injeção de falhas e medição de consumo).

## Autor

**Leonardo Augusto Soares Mendes**
