#include <WiFi.h>
#include <esp_now.h>
#include <RotaryEncoder.h>
#include <GFButton.h>

RotaryEncoder encoder(18, 19);
GFButton botao(21);

uint8_t endereco[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

int anguloEscolhido = 0;
int anguloBase = 0;
int ultimoAnguloBase = -1;
bool recebeuNovo = false;

void apertouBotao(GFButton &b) {
  esp_now_send(endereco, (uint8_t *)&anguloEscolhido, sizeof(anguloEscolhido));
  Serial.print(">> Alvo enviado: ");
  Serial.println(anguloEscolhido);
}

void recebeu(const esp_now_recv_info *info, const uint8_t *dados, int tam) {
  memcpy(&anguloBase, dados, sizeof(anguloBase));
  recebeuNovo = true;
}

void setup() {
  Serial.begin(9600);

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
}