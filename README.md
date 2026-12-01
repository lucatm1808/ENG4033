<p align="center">
  <img src="imagens/logo_puc_rio.png" alt="PUC-Rio" width="180">
</p>

# Mega Satélite Jantônio

![Arduino Mega](https://img.shields.io/badge/Arduino-Mega%202560-00979D?logo=arduino&logoColor=white)
![ESP32](https://img.shields.io/badge/ESP32-ESP--NOW-E7352C?logo=espressif&logoColor=white)
![Bluetooth](https://img.shields.io/badge/Bluetooth-HC--05-0082FC?logo=bluetooth&logoColor=white)

Projeto final da disciplina **ENG4033 – Microcontroladores**  
Pontifícia Universidade Católica do Rio de Janeiro (PUC-Rio)  
Período 2026.2, turma B. Professor: Jan K. S. Monitor: Antônio.

**Vídeo de apresentação:** *(link a ser incluído)*

---

## 1. Introdução

O Mega Satélite Jantônio é um projeto acadêmico desenvolvido para ser exibido no Planetário da Gávea, em uma exposição interativa. A proposta é aproximar o público do funcionamento de um satélite de verdade: em vez de apenas observar o modelo, o visitante o comanda por uma estação de controle e vê na tela a resposta do satélite.

Para isso, o protótipo reproduz, em escala reduzida, três funções presentes em satélites reais:

1. **Movimento:** o satélite gira em torno do próprio eixo até um ângulo escolhido pelo visitante, usando uma roda de reação.
2. **Geração de energia:** dois painéis solares laterais são inclinados por servomotores em busca da posição de maior tensão.
3. **Comunicação por código Morse:** o visitante acende e apaga o laser do satélite, e a estação traduz a mensagem recebida.

## 2. Arquitetura do sistema

O projeto usa quatro microcontroladores, dois no satélite e dois na estação de controle, ligados da seguinte forma:

```mermaid
flowchart LR
  subgraph CONTROLE["Estação de controle"]
    CM["Arduino Mega<br/>tela TFT, botões,<br/>potenciômetro, receptor de luz"]
    CE["ESP32<br/>encoder rotativo"]
  end
  subgraph SATELITE["Satélite"]
    SM["Arduino Mega<br/>servomotores, painéis solares, laser"]
    SE["ESP32<br/>MPU6050 e roda de reação"]
  end
  CM <-->|"Bluetooth (HC-05)"| SM
  CE -->|"Serial2"| CM
  CE <-->|"ESP-NOW"| SE
  SM -.->|"luz do laser (Morse)"| CM
```

- **Bluetooth (HC-05):** liga os dois Arduinos Mega. A estação envia o modo dos painéis, o ângulo escolhido e o estado do laser. O satélite responde com o ângulo dos painéis e a tensão média das duas placas.
- **ESP-NOW:** liga os dois ESP32. É o protocolo sem fio da Espressif, que dispensa roteador. Por ele passam o ângulo alvo e o ângulo medido do satélite.
- **Serial2:** o ESP32 da estação repassa ao Mega da estação o ângulo alvo e o ângulo do satélite, para exibição na tela.
- **Laser:** o laser do satélite aponta para um sensor de luz (LDR) na estação, que lê os pulsos e traduz a mensagem em Morse.

## 3. Subsistemas

### 3.1 Orientação dos painéis solares

Cada placa solar tem a sua entrada analógica: a placa esquerda é lida em A0 e a direita em A1. A cada 1 ms o satélite lê as duas placas, e a cada 20 leituras calcula a média das duas, o que reduz o ruído e resume a energia captada em um único valor. A média é convertida da escala do conversor (0 a 1023) para milivolts (0 a 5000 mV).

Os dois servomotores giram em sentidos opostos, pois estão montados em lados opostos do corpo: o direito recebe 180° − ângulo. O movimento é feito em passos de 1° a cada 30 ms, temporizados com `millis()`, para que o deslocamento seja suave e o programa não fique bloqueado.

O subsistema tem dois modos de operação, alternados por um botão da estação:

- **Manual:** o ângulo dos painéis (0° a 180°) é definido pelo potenciômetro da estação.
- **Automático:** o satélite faz uma varredura completa de 0° a 180°. Durante a varredura, registra a maior tensão média das duas placas e o ângulo correspondente, e ao final retorna a esse ângulo.

A cada 200 ms o satélite envia à estação o ângulo dos painéis e a tensão média das duas placas. A estação mostra a tensão atual, o gráfico da energia ao longo do tempo e a maior tensão já recebida.

### 3.2 Movimento do satélite por roda de reação

O satélite gira pelo princípio da conservação do momento angular. Quando o motor brushless acelera a roda de reação em um sentido, o corpo do satélite gira no sentido oposto.

O ângulo de giro (*yaw*) é medido pelo giroscópio do MPU6050 e convertido para o intervalo de 0° a 359°. O ângulo alvo é escolhido no encoder da estação, de 0° a 360° em passos de 10°, e enviado quando o botão do encoder é pressionado.

O controle é do tipo liga-desliga com tolerância de ±7°:

- Enquanto a diferença entre o alvo e o ângulo medido estiver fora dessa faixa, o ESP32 aplica pulsos ao motor por meio do ESC.
- Cada pulso acelera a roda e depois reduz a velocidade até zero.
- Quando a diferença entra na faixa de ±7°, o movimento é encerrado.

A cada 300 ms o satélite envia o ângulo medido. A estação desenha esse ângulo em um mostrador circular, em vermelho, junto com o alvo, em verde.

### 3.3 Comunicação por código Morse

Enquanto o botão do laser da estação está pressionado, o Mega do satélite mantém o laser aceso. A luz atinge o LDR da estação, que é lido a cada 10 ms.

Cada pulso de luz é classificado pela sua duração:

| Evento | Critério |
|---|---|
| Ponto | luz por menos de 400 ms |
| Traço | luz por 400 ms ou mais |
| Fim da letra | 2 s sem luz |
| Filtro de ruído | apagões menores que 90 ms são ignorados |

O código formado é comparado com a tabela Morse internacional (letras A–Z e algarismos 0–9).

No **desafio**, a tela mostra uma palavra para o visitante transmitir e, letra a letra, o que já foi recebido. Ao errar uma letra, a tela indica "Incorreto" na hora. Ao completar a palavra, indica "Correto!". Depois de 2,5 s aparece a palavra seguinte. A sequência começa pelo tutorial com SOS, que só avança quando é acertado, e depois segue com PLANETA, SATELITE, LUA, SOL, ESTRELA, 1969, COMETA, ORBITA e TERRA, voltando para PLANETA ao final.

### 3.4 Estação de controle

A estação reúne os comandos do visitante:

- tela TFT de 320×240;
- botão de modo dos painéis (manual ou automático);
- botão do laser;
- potenciômetro de ângulo dos painéis;
- encoder rotativo de ângulo alvo, com botão de envio;
- sensor de luz (LDR) que recebe o Morse.

A tela mostra:

- mostrador circular com o ângulo do satélite (vermelho) e o alvo (verde);
- indicador de inclinação dos painéis;
- gráfico da energia captada;
- modo de operação, ângulo do satélite, alvo e ângulo dos painéis;
- energia captada e energia máxima, em mV;
- palavra do desafio, letras recebidas e código Morse em andamento.

<p align="center">
  <img src="imagens/tela_controle.jpg" alt="Tela da estação de controle" width="600">
</p>
<p align="center"><em>Figura 1 – Tela da estação de controle durante o tutorial do desafio Morse.</em></p>

## 4. Protocolos de comunicação

| Origem → Destino | Meio | Formato da mensagem | Periodicidade |
|---|---|---|---|
| Mega da estação → Mega do satélite | Bluetooth, 9600 bps | `modo;laser;angulo` (ex.: `0;1;90`) | 50 ms |
| Mega do satélite → Mega da estação | Bluetooth, 9600 bps | `angulo;tensao_mV` (ex.: `92;3150`), com a tensão média das duas placas | 200 ms |
| ESP32 da estação → ESP32 do satélite | ESP-NOW | ângulo alvo (inteiro, em graus) | ao pressionar o botão do encoder |
| ESP32 do satélite → ESP32 da estação | ESP-NOW | ângulo medido (0 a 359) | 300 ms |
| ESP32 da estação → Mega da estação | Serial2, 9600 bps | `alvo;atual` | a cada ângulo recebido e a cada mudança de alvo |

No campo `modo`, 0 indica manual e 1 indica automático. No campo `laser`, 1 indica laser aceso.

Os módulos HC-05 foram configurados previamente por comandos AT, a 38400 bps:

| Módulo | Configuração |
|---|---|
| Satélite | escravo (`AT+ROLE=0`), senha `0000` |
| Estação | mestre (`AT+ROLE=1`), conexão a endereço fixo (`AT+CMODE=0`, `AT+BIND=` endereço do módulo do satélite), senha `0000`, comunicação a 9600 bps (`AT+UART=9600,0,0`) |

## 5. Hardware e ligações

### 5.1 Satélite

| Placa | Componente | Pino |
|---|---|---|
| Arduino Mega | Servomotor do painel esquerdo | 9 |
| Arduino Mega | Servomotor do painel direito | 10 |
| Arduino Mega | Placa solar esquerda (+) | A0 |
| Arduino Mega | Placa solar direita (+) | A1 |
| Arduino Mega | Placas solares (−) | GND |
| Arduino Mega | Laser | 13 |
| Arduino Mega | HC-05 | TX1 (18) → RXD, RX1 (19) ← TXD |
| ESP32 | ESC do motor brushless | GPIO 18 |
| ESP32 | MPU6050 (I2C) | SDA: GPIO 21, SCL: GPIO 22 |

### 5.2 Estação de controle

| Placa | Componente | Pino |
|---|---|---|
| Arduino Mega | Shield TFT MCUFRIEND (320×240) | encaixado sobre a placa |
| Arduino Mega | Botão de modo | A8 |
| Arduino Mega | Botão do laser | A9 |
| Arduino Mega | Potenciômetro dos painéis | A10 |
| Arduino Mega | Sensor de luz (LDR) | 22 |
| Arduino Mega | HC-05 | TX1 (18) → RXD, RX1 (19) ← TXD |
| Arduino Mega | ESP32 da estação | RX2 (17) ← GPIO 17 do ESP32 |
| ESP32 | Encoder rotativo (CLK, DT) | GPIO 18, GPIO 19 |
| ESP32 | Botão do encoder | GPIO 21 |

## 6. Diagramas esquemáticos

### 6.1 Estação de controle

<p align="center">
  <img src="diagramas/controle.png" alt="Diagrama esquemático da estação de controle">
</p>
<p align="center"><em>Figura 2 – Diagrama esquemático da estação de controle.</em></p>

O arquivo-fonte do diagrama, em Fritzing, está em `diagramas/controle.fzz`.

### 6.2 Satélite

<p align="center">
  <img src="diagramas/corpo_satelite.png" alt="Diagrama esquemático do satélite">
</p>
<p align="center"><em>Figura 3 – Diagrama esquemático do satélite.</em></p>

O arquivo-fonte do diagrama, em Fritzing, está em `diagramas/corpo_satelite.fzz`.

## 7. Organização do repositório

```
├── satelite/
│   ├── satelite_mega/satelite_mega.ino     painéis solares, laser e Bluetooth
│   └── satelite_esp32/satelite_esp32.ino   roda de reação, MPU6050 e ESP-NOW
├── controle/
│   ├── controle_mega/controle_mega.ino     tela, botões, receptor Morse e Bluetooth
│   └── controle_esp32/controle_esp32.ino   encoder, ESP-NOW e Serial2 para o Mega
├── diagramas/
│   ├── controle.fzz                        diagrama da estação (Fritzing)
│   ├── controle.png
│   ├── corpo_satelite.fzz                  diagrama do satélite (Fritzing)
│   └── corpo_satelite.png
└── imagens/
    ├── logo_puc_rio.png
    └── tela_controle.jpg
```

## 8. Compilação e carregamento

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software). No Gerenciador de Placas, instale o pacote **esp32** da Espressif, versão 3.x.
2. Instale as bibliotecas de cada programa pelo Gerenciador de Bibliotecas:

| Programa | Placa selecionada na IDE | Bibliotecas |
|---|---|---|
| `satelite_mega` | Arduino Mega 2560 | Servo |
| `satelite_esp32` | ESP32 Dev Module | ESP32Servo, MPU6050_light |
| `controle_mega` | Arduino Mega 2560 | Adafruit GFX, MCUFRIEND_kbv, GFButton |
| `controle_esp32` | ESP32 Dev Module | RotaryEncoder, GFButton |

3. Abra cada arquivo `.ino` a partir da sua pasta e carregue-o na placa correspondente.
4. Ligue o satélite em repouso. Nos primeiros segundos, o ESP32 calibra o MPU6050, e qualquer movimento nesse intervalo compromete a medida de ângulo.

## 9. Equipe

| Integrante | Responsabilidade |
|---|---|
| Lucas | Movimento do satélite: roda de reação, MPU6050 e encoder |
| Gabriel | Código Morse: laser, sensor de luz e tradução; diagrama da estação |
| Luca | Painéis solares: servomotores, leitura das placas solares e varredura automática |
| Rafael | Estação de controle: tela, botões e potenciômetro |
