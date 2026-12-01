# 🛰️ Mini-Satélite Educacional

![Arduino Mega](https://img.shields.io/badge/Arduino-Mega%202560-00979D?logo=arduino&logoColor=white)
![ESP32](https://img.shields.io/badge/ESP32-ESP--NOW-E7352C?logo=espressif&logoColor=white)
![Bluetooth](https://img.shields.io/badge/Bluetooth-HC--05-0082FC?logo=bluetooth&logoColor=white)
![PUC-Rio](https://img.shields.io/badge/PUC--Rio-ENG4033-1F3A68)

Projeto final de **ENG4033 – Microcontroladores** (PUC-Rio, 2026.2, turma B, Prof. Jan K. S.).

Um mini-satélite que **gira sozinho até o ângulo escolhido** com uma roda de reação, **inclina os painéis solares** procurando a maior energia e **conversa em código Morse** usando um laser. Tudo é comandado por uma **estação de controle** com tela TFT, botões, potenciômetro e encoder, e os dados do satélite voltam em tempo real para a tela.

🎥 **Vídeo de apresentação:** *(link aqui)*

---

## 👥 Equipe

| Parte | Responsável | O que faz |
|---|---|---|
| Roda de reação | Lucas | ESP32 + MPU6050 + motor brushless: gira o satélite até o ângulo alvo |
| Morse | Gabriel | Laser no satélite e receptor de luz no controle, com o desafio de palavras |
| Painéis solares | Luca | Dois servos inclinam os painéis; modo manual e varredura automática |
| Estação de controle | Rafael | Tela TFT, botões, potenciômetro e encoder; mostra tudo o que o satélite manda |

---

## 🧭 Como funciona

```mermaid
flowchart LR
  subgraph CONTROLE["Estação de controle"]
    CM["Mega do controle<br/>tela TFT, botões,<br/>potenciômetro, receptor de luz"]
    CE["ESP32 do controle<br/>encoder"]
  end
  subgraph SATELITE["Satélite"]
    SM["Mega do satélite<br/>servos, painel solar, laser"]
    SE["ESP32 do satélite<br/>MPU6050 + motor"]
  end
  CM <-->|"Bluetooth (HC-05)"| SM
  CE -->|"Serial2"| CM
  CE <-->|"ESP-NOW"| SE
  SM -.->|"laser em Morse"| CM
```

**Painéis solares**
- **Manual:** o potenciômetro escolhe o ângulo dos painéis (0° a 180°) e os servos andam 1° a cada 30 ms até chegar.
- **Automático:** o botão de modo liga a varredura. Os painéis vão de 0° a 180° medindo a tensão da placa e voltam para o ângulo de maior energia.
- A tela mostra o ângulo, a tensão atual, o gráfico da energia e a energia máxima.

**Giro do satélite (roda de reação)**
- No encoder se escolhe o ângulo alvo, de 10° em 10°, e o botão do encoder envia.
- O ESP32 do satélite lê o ângulo no MPU6050 e dá pulsos no motor até ficar a menos de 7° do alvo.
- A tela mostra o ângulo atual (vermelho) e o alvo (verde) numa bússola.

**Morse**
- Segurar o botão do laser acende o laser do satélite, e a luz bate no receptor do controle.
- Luz por menos de 400 ms é ponto, e por mais tempo é traço. 2 s apagado fecha a letra.
- **Desafio:** a tela mostra uma palavra para escrever em Morse. Começa pelo tutorial com **SOS** e depois segue para PLANETA, SATELITE, LUA, SOL, ESTRELA, 1969, COMETA, ORBITA e TERRA.

---

## 📁 Estrutura do repositório

```
├── satelite/
│   ├── satelite_mega/satelite_mega.ino     painéis solares + laser + Bluetooth
│   └── satelite_esp32/satelite_esp32.ino   roda de reação (MPU6050 + motor) + ESP-NOW
├── controle/
│   ├── controle_mega/controle_mega.ino     tela, botões, potenciômetro, receptor Morse, Bluetooth
│   └── controle_esp32/controle_esp32.ino   encoder + ESP-NOW + Serial2 para o Mega
└── diagramas/
    ├── controle.fzz                        diagrama do controle (Fritzing)
    └── controle.png
```

---

## 🔌 Ligações

### Satélite

| Placa | Componente | Pino |
|---|---|---|
| Mega | Servo do painel esquerdo | 9 |
| Mega | Servo do painel direito (espelhado: 180° − ângulo) | 10 |
| Mega | Placa solar (tensão) | A0 |
| Mega | Laser KY-008 | 13 |
| Mega | HC-05 (escravo) | TX1 (18) → RXD com divisor 1 kΩ / 2 kΩ, RX1 (19) ← TXD |
| ESP32 | ESC do motor brushless | GPIO 18 |
| ESP32 | MPU6050 | SDA 21, SCL 22 |

### Controle

| Placa | Componente | Pino |
|---|---|---|
| Mega | Shield TFT (MCUFRIEND, 320×240) | encaixado no Mega |
| Mega | Botão de modo (manual / automático) | A8 |
| Mega | Botão do laser (Morse) | A9 |
| Mega | Potenciômetro dos painéis | A10 |
| Mega | Receptor de luz (LDR) | 22 |
| Mega | HC-05 (mestre) | TX1 (18) → RXD com divisor 1 kΩ / 2 kΩ, RX1 (19) ← TXD |
| Mega | ESP32 do controle | RX2 (17) ← GPIO 17 do ESP32 |
| ESP32 | Encoder (CLK, DT) | GPIO 18, 19 |
| ESP32 | Botão do encoder | GPIO 21 |

---

## 🗺️ Diagramas

### Controle

![Diagrama do controle](diagramas/controle.png)

### Satélite

> 📌 *Espaço reservado para o diagrama do satélite (`diagramas/satelite.png`).*

---

## 📸 Tela do controle

> 📌 *Espaço reservado para a foto da tela do controle.*

---

## 📡 Comunicação

| De → Para | Meio | Mensagem | Quando |
|---|---|---|---|
| Mega do controle → Mega do satélite | Bluetooth, 9600 | `modo;laser;angulo` (ex.: `0;1;90`) | a cada 50 ms |
| Mega do satélite → Mega do controle | Bluetooth, 9600 | `angulo;tensao_mV` (ex.: `92;3150`) | a cada 200 ms |
| ESP32 do controle → ESP32 do satélite | ESP-NOW | ângulo alvo | ao apertar o botão do encoder |
| ESP32 do satélite → ESP32 do controle | ESP-NOW | ângulo atual (0 a 359) | a cada 300 ms |
| ESP32 do controle → Mega do controle | Serial2, 9600 | `alvo;atual` | a cada ângulo que chega do satélite e quando o alvo muda |

Em `modo`, 0 é manual e 1 é automático. Em `laser`, 1 é ligado.

Os dois HC-05 já estão configurados e pareados. Se precisar refazer, é pelo modo AT a 38400, segurando o botão do módulo ao ligar:

| Módulo | Configuração |
|---|---|
| Satélite (escravo) | `AT+ROLE=0`, senha `0000` |
| Controle (mestre) | `AT+ROLE=1`, `AT+CMODE=0`, `AT+BIND=` endereço do módulo do satélite, senha `0000`, `AT+UART=9600,0,0` |

---

## ▶️ Como carregar os códigos

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software) e, no Gerenciador de Placas, o pacote **esp32** da Espressif (versão 3.x).
2. Instale as bibliotecas pelo Gerenciador de Bibliotecas:

| Código | Placa na IDE | Bibliotecas |
|---|---|---|
| `satelite_mega` | Arduino Mega 2560 | Servo |
| `satelite_esp32` | ESP32 Dev Module | ESP32Servo, MPU6050_light |
| `controle_mega` | Arduino Mega 2560 | Adafruit GFX, MCUFRIEND_kbv, GFButton |
| `controle_esp32` | ESP32 Dev Module | RotaryEncoder, GFButton |

3. Abra cada `.ino` pela sua pasta e carregue na placa correspondente.
4. Ligue o satélite parado: o ESP32 calibra o MPU6050 nos primeiros segundos.
