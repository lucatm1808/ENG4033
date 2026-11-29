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
char linhaRecebida[40];   // linha do Mega do satelite
bool recebeuLinha = false;

void apertouBotao(GFButton &b) {
  esp_now_send(endereco, (uint8_t *)&anguloEscolhido, sizeof(anguloEscolhido));
  Serial.print(">> Alvo enviado: ");
  Serial.println(anguloEscolhido);
}

void recebeu(const esp_now_recv_info *info, const uint8_t *dados, int tam) {
  if (tam == sizeof(anguloBase)) {
    memcpy(&anguloBase, dados, sizeof(anguloBase));
    recebeuNovo = true;
  } else if (tam < (int)sizeof(linhaRecebida)) {
    // qualquer outro tamanho e uma linha de texto do Mega do satelite
    memcpy(linhaRecebida, dados, tam);
    linhaRecebida[tam] = '\0';
    recebeuLinha = true;
  }
}

// manda para o Mega do controle a linha do giro "G;alvo;atual"
void enviarGiroParaMega() {
  Serial2.print("G;");
  Serial2.print(anguloEscolhido);
  Serial2.print(";");
  Serial2.println(anguloBase);
}

void setup() {
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);  // RX2 = 16 (TX1 do Mega, com divisor), TX2 = 17 (RX1 do Mega)
  Serial2.setTimeout(20);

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

  // linha do Mega do controle -> satelite
  // vai com o \n e o \0, entao nunca tem 4 bytes (o tamanho do int do angulo)
  if (Serial2.available() > 0) {
    String texto = Serial2.readStringUntil('\n');
    texto.trim();
    texto += "\n";
    esp_now_send(endereco, (uint8_t *)texto.c_str(), texto.length() + 1);
  }

  // linha do Mega do satelite -> Mega do controle
  if (recebeuLinha) {
    recebeuLinha = false;
    Serial2.print(linhaRecebida);
  }

  if (recebeuNovo) {
    recebeuNovo = false;
    enviarGiroParaMega();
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
    enviarGiroParaMega();
    Serial.print("Escolhendo: ");
    Serial.println(anguloEscolhido);
  }
}