# ESP-IDF + Wokwi + MPU6050

Projeto acadêmico de aplicação embarcada utilizando ESP-IDF, ESP32-S3 e sensor MPU6050 simulado no Wokwi.

## Objetivo

Ler dados simulados do sensor MPU6050 e exibir no monitor serial:

- Aceleração nos eixos X, Y e Z
- Giroscópio nos eixos X, Y e Z
- Temperatura

## Tecnologias utilizadas

- ESP-IDF
- Linguagem C
- Wokwi Simulator
- ESP32-S3
- Sensor MPU6050
- Comunicação I2C

## Ligações do circuito

| ESP32-S3 | MPU6050 |
|---|---|
| 3V3 | VCC |
| GND | GND |
| GPIO8 | SDA |
| GPIO9 | SCL |

## Como compilar

No terminal ESP-IDF, execute:

idf.py set-target esp32s3

idf.py build

## Status do projeto

O projeto foi implementado em C com ESP-IDF e compilou com sucesso.

A simulação foi aberta no Wokwi, com o circuito montado, porém durante os testes realizados o terminal serial do Wokwi não exibiu as leituras esperadas. Por esse motivo, a entrega inclui o código-fonte, o circuito montado, o build concluído e a observação técnica sobre a etapa final da simulação.