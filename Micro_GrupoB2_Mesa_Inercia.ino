#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <MPU6050_light.h>

Servo motor;
MPU6050 sensor(Wire);

uint8_t endereco[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

int alvo = 0;
int velocidade = 0;
int tolerancia = 7;
bool movendo = false;
unsigned long ultimoEnvio = 0;
unsigned long instantePasso = 0;   // ultimo passo do pulso do motor
char linhaRecebida[40];   // linha do Mega do controle
bool recebeuLinha = false;

void recebeu(const esp_now_recv_info *info, const uint8_t *dados, int tam) {
  if (tam == sizeof(alvo)) {
    memcpy(&alvo, dados, sizeof(alvo));
    movendo = true;
  } else if (tam < (int)sizeof(linhaRecebida)) {
    // qualquer outro tamanho e uma linha de texto do Mega do controle
    memcpy(linhaRecebida, dados, tam);
    linhaRecebida[tam] = '\0';
    recebeuLinha = true;
  }
}

// repassa as linhas entre o Mega do satelite e o controle
void trocarLinhasComMega() {
  // Mega do satelite -> controle (vai com o \n e o \0, nunca tem 4 bytes)
  if (Serial2.available() > 0) {
    String texto = Serial2.readStringUntil('\n');
    texto.trim();
    texto += "\n";
    esp_now_send(endereco, (uint8_t *)texto.c_str(), texto.length() + 1);
  }
  // controle -> Mega do satelite
  if (recebeuLinha) {
    recebeuLinha = false;
    Serial2.print(linhaRecebida);
  }
}

void setup() {
  Wire.begin();
  Serial2.begin(9600, SERIAL_8N1, 16, 17);  // RX2 = 16 (TX1 do Mega, com divisor), TX2 = 17 (RX1 do Mega)
  Serial2.setTimeout(20);

  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(recebeu);

  esp_now_peer_info_t par = {};
  memcpy(par.peer_addr, endereco, 6);
  esp_now_add_peer(&par);

  motor.attach(18);
  motor.write(0);

  sensor.begin();
  delay(2000);
  sensor.calcOffsets();
}

void loop() {
  sensor.update();
  trocarLinhasComMega();
  int angulo = sensor.getAngleZ();
  angulo = angulo % 360;
  if (angulo < 0) {
    angulo = angulo + 360;  // deixa sempre entre 0 e 359
  }

  if (millis() - ultimoEnvio > 300) {
    esp_now_send(endereco, (uint8_t *)&angulo, sizeof(angulo));
    ultimoEnvio = millis();
  }

  if (velocidade > 0) {
    // pulso em andamento: desce 1 a cada 15 ms (antes era um while com delay)
    if (millis() - instantePasso >= 15) {
      instantePasso = millis();
      velocidade--;
      motor.write(velocidade);
    }
  }
  else if (movendo == true) {
    int erro = alvo - angulo;

    if (erro < 0){
      erro = erro +360;
    }

    if (erro <= tolerancia || erro >= 360 -tolerancia) {
      movendo = false;
    } else {
      velocidade = 40;
      motor.write(velocidade);
      instantePasso = millis();
    }
  }
}