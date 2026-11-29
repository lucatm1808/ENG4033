#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <MPU6050_light.h>

Servo motor;
MPU6050 sensor(Wire);

uint8_t endereco[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

// Ligacao com o Mega do satelite (Serial2 do ESP)
// GPIO16 (RX2) <- TX1 18 do Mega (com divisor de tensao 5V -> 3,3V)
// GPIO17 (TX2) -> RX1 19 do Mega
const int RX_MEGA = 16;
const int TX_MEGA = 17;

// Tipos de pacote que vao pelo ESP-NOW (iguais aos do ESP do controle)
const uint8_t TIPO_LINHA_MEGA = 1;
const uint8_t TIPO_ALVO = 2;
const uint8_t TIPO_ANGULO_MESA = 3;

struct Pacote {
  uint8_t tipo;
  int valor;
  char linha[32];
};

int alvo = 0;
int velocidade = 0;
int tolerancia = 7;
bool movendo = false;
unsigned long ultimoEnvio = 0;

// pulso do motor sem delay: comeca em 40 e desce 1 a cada 15 ms
bool emPulso = false;
unsigned long instantePasso = 0;

// linha que chegou do controle e ainda precisa ir para o Mega
char linhaParaMega[32];
volatile bool temLinhaParaMega = false;

// ultima linha do controle, para apagar o laser se a conexao cair
char ultimaLinhaControle[32] = "";
unsigned long instanteUltimaLinhaControle = 0;
bool laserDesligadoPorSeguranca = false;

// linha que esta chegando do Mega, letra por letra
char linhaDoMega[32];
int tamLinhaDoMega = 0;

void recebeu(const esp_now_recv_info *info, const uint8_t *dados, int tam) {
  if (tam != sizeof(Pacote)) {
    return;  // pacote de outro aparelho
  }
  Pacote p;
  memcpy(&p, dados, sizeof(p));

  if (p.tipo == TIPO_ALVO) {
    alvo = p.valor;
    movendo = true;
  }
  else if (p.tipo == TIPO_LINHA_MEGA) {
    p.linha[sizeof(p.linha) - 1] = '\0';
    strcpy(linhaParaMega, p.linha);
    temLinhaParaMega = true;
  }
}

// junta as letras que chegam do Mega e manda a linha inteira para o controle
void lerLinhaDoMega() {
  while (Serial2.available() > 0) {
    char c = Serial2.read();
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      if (tamLinhaDoMega > 0) {
        Pacote p = {};
        p.tipo = TIPO_LINHA_MEGA;
        memcpy(p.linha, linhaDoMega, tamLinhaDoMega);
        esp_now_send(endereco, (uint8_t *)&p, sizeof(p));
      }
      tamLinhaDoMega = 0;
    }
    else if (tamLinhaDoMega < (int)sizeof(linhaDoMega) - 1) {
      linhaDoMega[tamLinhaDoMega] = c;
      tamLinhaDoMega++;
    }
  }
}

void setup() {
  Serial2.begin(9600, SERIAL_8N1, RX_MEGA, TX_MEGA);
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
  lerLinhaDoMega();

  // linha do controle -> Mega do satelite
  if (temLinhaParaMega) {
    char copia[32];
    strcpy(copia, linhaParaMega);
    temLinhaParaMega = false;
    Serial2.println(copia);
    strcpy(ultimaLinhaControle, copia);
    instanteUltimaLinhaControle = millis();
    laserDesligadoPorSeguranca = false;
  }

  // seguranca: sem noticias do controle por 500 ms, manda a ultima linha com o laser apagado
  // a linha e "modo;led;angulo", o led e o caractere na posicao 2
  if (!laserDesligadoPorSeguranca && strlen(ultimaLinhaControle) >= 3
      && millis() - instanteUltimaLinhaControle > 500) {
    ultimaLinhaControle[2] = '0';
    Serial2.println(ultimaLinhaControle);
    laserDesligadoPorSeguranca = true;
  }

  int angulo = sensor.getAngleZ();
  angulo = angulo % 360;
  if (angulo < 0) {
    angulo = angulo + 360;  // deixa sempre entre 0 e 359
  }

  if (millis() - ultimoEnvio > 300) {
    Pacote p = {};
    p.tipo = TIPO_ANGULO_MESA;
    p.valor = angulo;
    esp_now_send(endereco, (uint8_t *)&p, sizeof(p));
    ultimoEnvio = millis();
  }

  if (emPulso) {
    // continua o pulso: desce a velocidade 1 a cada 15 ms (antes era um while com delay)
    if (millis() - instantePasso >= 15) {
      instantePasso = millis();
      velocidade--;
      motor.write(velocidade);
      if (velocidade <= 0) {
        motor.write(0);
        emPulso = false;
      }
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
      emPulso = true;
      instantePasso = millis();
    }
  }
}
