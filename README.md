# Hardware and PCB Portfolio

Repositorio com projetos de esquematicos, layouts de placa de circuito impresso (PCB) e circuitos eletronicos desenvolvidos em contexto academico e de prototipagem em Engenharia Eletronica (UnB - FCTE).

## Estrutura do Repositorio

- `01-analisador-espectro-rf`: Analisador de espectro RF portatil (sistema 3,3 V) com ESP32-WROOM-32, RTL2832U, regulacao AMS1117-3.3, interface I2C/SPI e display OLED, desenvolvido no EasyEDA.
- `02-micromouse-hardware`: Arquitetura de hardware de robo autonomo Micromouse com ESP32-WROOM-32D, tres sensores a laser VL53L0X em barramento I2C com controle XSHUT, ponte H TB6612FNG e regulacao DC-DC, desenvolvido no KiCad.
- `03-circuitos-analogicos-e-potencia`: Circuitos de condicionamento de sinais analogicos com LM358, filtro ativo passa-baixas e acionamento AC isolado com optotriac EL3022 e TRIAC BT134, desenvolvidos no EasyEDA.
- `04-provas-pcb-unb`: Provas feitas dentro da Universidade de Brasília.
- `05-monitor_de_baterias_3s`: Sistema de monitoramento de baterias (BMS) 3S Li-ion (9,0 V – 12,6 V) voltado ao subsistema de potência (EPS) de um PocketQube, com comunicação I²C com o OBDH e foco em baixo consumo (~100 µA).

## Observacoes

- Cada pasta contem documentacao resumida, imagens de referencia e arquivos exportados do projeto correspondente.
- Para revisao de detalhes de esquematico e roteamento, consulte as imagens e arquivos disponiveis em cada diretorio.
