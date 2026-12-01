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

void recebeu(const esp_now_recv_info *info, const uint8_t *dados, int tam) {
  memcpy(&alvo, dados, sizeof(alvo));
  movendo = true;
}

void setup() {
  Wire.begin();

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
  int angulo = sensor.getAngleZ();
  angulo = angulo % 360;
  if (angulo < 0) {
    angulo = angulo + 360;  // deixa sempre entre 0 e 359
  }

  if (millis() - ultimoEnvio > 300) {
    esp_now_send(endereco, (uint8_t *)&angulo, sizeof(angulo));
    ultimoEnvio = millis();
  }

  if (movendo == true) {
    int erro = alvo - angulo;

    if (erro < 0){
      erro = erro +360;
    }

    if (erro <= tolerancia || erro >= 360 -tolerancia) {
      movendo = false;
    } else {
      velocidade = 40;
      motor.write(velocidade);

      while (velocidade > 0) {
        velocidade--;
        motor.write(velocidade);
        sensor.update();
      }
      motor.write(0);
    }
  }
}
