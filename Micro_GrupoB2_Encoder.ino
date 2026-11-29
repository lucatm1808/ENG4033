#include <WiFi.h>
#include <esp_now.h>
#include <RotaryEncoder.h>
#include <GFButton.h>

RotaryEncoder encoder(18, 19);
GFButton botao(21);

uint8_t endereco[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

// Ligacao com o Mega do controle (Serial2 do ESP)
// GPIO16 (RX2) <- TX1 18 do Mega (com divisor de tensao 5V -> 3,3V)
// GPIO17 (TX2) -> RX1 19 do Mega
const int RX_MEGA = 16;
const int TX_MEGA = 17;

// Tipos de pacote que vao pelo ESP-NOW
const uint8_t TIPO_LINHA_MEGA = 1;   // linha de texto de um Mega para o outro
const uint8_t TIPO_ALVO = 2;         // angulo alvo do giro (controle -> satelite)
const uint8_t TIPO_ANGULO_MESA = 3;  // angulo atual da mesa (satelite -> controle)

struct Pacote {
  uint8_t tipo;
  int valor;        // usado nos tipos 2 e 3
  char linha[32];   // usado no tipo 1
};

int anguloEscolhido = 0;
int anguloBase = 0;
int ultimoAnguloBase = -1;
bool recebeuNovo = false;

// linha que chegou do satelite e ainda precisa ir para o Mega
char linhaParaMega[32];
volatile bool temLinhaParaMega = false;

// linha que esta chegando do Mega, letra por letra
char linhaDoMega[32];
int tamLinhaDoMega = 0;

unsigned long ultimoEnvioGiro = 0;

void apertouBotao(GFButton &b) {
  Pacote p = {};
  p.tipo = TIPO_ALVO;
  p.valor = anguloEscolhido;
  esp_now_send(endereco, (uint8_t *)&p, sizeof(p));
  Serial.print(">> Alvo enviado: ");
  Serial.println(anguloEscolhido);
}

void recebeu(const esp_now_recv_info *info, const uint8_t *dados, int tam) {
  if (tam != sizeof(Pacote)) {
    return;  // pacote de outro aparelho
  }
  Pacote p;
  memcpy(&p, dados, sizeof(p));

  if (p.tipo == TIPO_ANGULO_MESA) {
    anguloBase = p.valor;
    recebeuNovo = true;
  }
  else if (p.tipo == TIPO_LINHA_MEGA) {
    p.linha[sizeof(p.linha) - 1] = '\0';
    strcpy(linhaParaMega, p.linha);
    temLinhaParaMega = true;
  }
}

// junta as letras que chegam do Mega e manda a linha inteira para o satelite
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
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RX_MEGA, TX_MEGA);

  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(recebeu);

  esp_now_peer_info_t par = {};
  memcpy(par.peer_addr, endereco, 6);
  esp_now_add_peer(&par);

  botao.setPressHandler(apertouBotao);
}

void loop() {
  encoder.tick();
  botao.process();
  lerLinhaDoMega();

  // linha do satelite -> Mega do controle
  if (temLinhaParaMega) {
    char copia[32];
    strcpy(copia, linhaParaMega);
    temLinhaParaMega = false;
    Serial2.println(copia);
  }

  if (recebeuNovo) {
    recebeuNovo = false;
    if (anguloBase != ultimoAnguloBase) {
      ultimoAnguloBase = anguloBase;
      Serial.print("Base em: ");
      Serial.println(anguloBase);
    }
  }

  int cliques = encoder.getPosition();

  if (cliques < 0) {
    cliques = 0;
    encoder.setPosition(0);
  }
  if (cliques > 36) {
    cliques = 36;
    encoder.setPosition(36);
  }

  int novoAngulo = cliques * 10;

  if (novoAngulo != anguloEscolhido) {
    anguloEscolhido = novoAngulo;
    Serial.print("Escolhendo: ");
    Serial.println(anguloEscolhido);
  }

  // giro para a tela do Mega: "G;alvo;atual" a cada 200 ms
  if (millis() - ultimoEnvioGiro >= 200) {
    ultimoEnvioGiro = millis();
    Serial2.print("G;");
    Serial2.print(anguloEscolhido);
    Serial2.print(";");
    Serial2.println(anguloBase);
  }
}
