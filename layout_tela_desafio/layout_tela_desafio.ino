#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <math.h>
#include <GFButton.h>

MCUFRIEND_kbv tela;
GFButton botao1(A8);
GFButton botao2(A9);

int pot_motor = A10;
int angulo_pot = 0;
int ultimo_angulo_pot = -1;
int yaw_atual = 0;          // angulo da mesa (MPU6050), vem do ESP
int yaw_alvo = 0;           // angulo escolhido no encoder do ESP
int ultimo_yaw_atual = -999;
int ultimo_yaw_alvo = -999;
unsigned long instante_anterior = 0;
int energia_anterior=0;
int energia_max = 0;
int angulo_max = 0;
bool modo = false; // false (0) é manual, true (1) é automatico
bool estado_led = false; // false (0) é off, true (1) é on
int x = 0;
int energia_atual = 0;
const int sensorMorse = 22; //SENSOR MORSE
const int LUZ_DETECTADA = LOW;
unsigned long instanteLeituraMorse = 0;
unsigned long instanteMudancaMorse = 0;
bool luzAnterior = false;
unsigned long instanteUltimaLuz = 0;
const unsigned long FILTRO_PISCADA = 90;
String codigoAtualMorse = "";
String mensagemMorse = "";
// Desafio: a pessoa escreve a palavra em Morse com o LED
String palavras[] = { "PLANETA", "SATELITE", "LUA", "SOL", "ESTRELA", "1969" , "COMETA", "ORBITA", "TERRA" };
const int QTD_PALAVRAS = 9;
int indicePalavra = 0;
String tentativa = "";              // letras que a pessoa ja escreveu
bool mostrandoResultado = false;
bool acertou = false;
unsigned long instanteResultado = 0;
const unsigned long TEMPO_RESULTADO = 2500;
char caracteresMorse[] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9' };
String tabelaMorse[] = {
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..", "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----."
};

void mudar_modo() {
  if (modo == false) {
    tela.fillRect(42, 135, 70, 8, TFT_BLACK);
    tela.setCursor(42, 135);
    tela.setTextColor(TFT_WHITE);
    tela.setTextSize(1);
    tela.print("Automatico");
    modo = true;
  } else {
    tela.fillRect(42, 135, 70, 8, TFT_BLACK);
    tela.setCursor(42, 135);
    tela.setTextColor(TFT_WHITE);
    tela.setTextSize(1);
    tela.print("Manual");
    modo = false;
  }
}

void ligar_led() {
  estado_led= true;
}

void desligar_led() {
  estado_led= false;
}

char traduzirMorse(String codigo) {
  for (int i = 0; i < 36; i++) {
    if (codigo == tabelaMorse[i]) {
      return caracteresMorse[i];
    }
  }
  return '?';
}

void atualizarTelaMorse() {
  tela.fillRect(12, 184, 296, 36, TFT_BLACK);

  // Linha 1: "PLANETA -> PLAN"
  tela.setTextSize(2);
  tela.setCursor(16, 187);
  tela.setTextColor(TFT_WHITE);
  tela.print(palavras[indicePalavra]);
  tela.setTextColor(TFT_CYAN);
  tela.print(" -> ");
  if (mostrandoResultado) {
    tela.setTextColor(acertou ? TFT_GREEN : TFT_RED);
  } else {
    tela.setTextColor(TFT_YELLOW);
  }
  tela.print(tentativa);

  // Linha 2: resultado ou o Morse que ja foi recebido
  tela.setTextSize(1);
  tela.setCursor(16, 208);
  if (mostrandoResultado) {
    if (acertou) {
      tela.setTextColor(TFT_GREEN);
      tela.print("Correto!");
    } else {
      tela.setTextColor(TFT_RED);
      tela.print("Incorreto");
    }
  } else {
    tela.setTextColor(TFT_WHITE);
    tela.print("Morse: ");
    tela.print(mensagemMorse);      // letras ja fechadas
    tela.setTextColor(TFT_YELLOW);
    tela.print(codigoAtualMorse);   // letra que esta sendo escrita agora
  }
}

void conferirPalavra() {
  acertou = (tentativa == palavras[indicePalavra]);
  mostrandoResultado = true;
  instanteResultado = millis();
  atualizarTelaMorse();
}

void proximaPalavra() {
  indicePalavra = (indicePalavra + 1);
  tentativa = "";
  mensagemMorse = "";
  codigoAtualMorse = "";
  mostrandoResultado = false;
  if (indicePalavra >= QTD_PALAVRAS)
    {
      indicePalavra=0;
    }
  atualizarTelaMorse();
}

void finalizarLetraMorse() {
  if (codigoAtualMorse.length() == 0) {
    return;
  }

  if (mostrandoResultado) {
    codigoAtualMorse = "";
    return;
  }

  char letra = traduzirMorse(codigoAtualMorse);

  tentativa += letra;
  mensagemMorse += codigoAtualMorse + " ";   // espaco separa as letras na tela
  codigoAtualMorse = "";

  String alvo = palavras[indicePalavra];

  if (!alvo.startsWith(tentativa)) {
    // errou uma letra: ja da "Incorreto", nao precisa esperar o resto
    conferirPalavra();
  } else if (tentativa == alvo) {
    // escreveu a palavra inteira certa
    conferirPalavra();
  } else {
    // ate aqui esta certo, falta letra
    atualizarTelaMorse();
  }
}

void atualizarReceptorMorse() {
  unsigned long agora = millis();
  
  if (agora - instanteLeituraMorse < 10) {
    return;
  }

  instanteLeituraMorse = agora;
  bool leitura = (digitalRead(sensorMorse) == LUZ_DETECTADA);
  if (leitura) {
    instanteUltimaLuz = agora;
  }
  // evitar mau contato
  bool luzAtual = leitura || (luzAnterior && agora - instanteUltimaLuz < FILTRO_PISCADA);

  if (luzAtual != luzAnterior) {
    if (luzAnterior) {
      // apagou de verdade: a luz terminou na ultima vez em que foi vista
      unsigned long duracao = instanteUltimaLuz - instanteMudancaMorse;
      if (!mostrandoResultado) {
        if (duracao < 400) {
          codigoAtualMorse += ".";
        } else {
          codigoAtualMorse += "-";
        }
        atualizarTelaMorse();   // mostra o ponto/traco na hora
      }
      instanteMudancaMorse = instanteUltimaLuz;
    } else {
      instanteMudancaMorse = agora;
    }
    luzAnterior = luzAtual;
  }
  
  if (!luzAtual) {
    unsigned long tempoApagado = agora - instanteMudancaMorse;
    if (tempoApagado >= 2000 && codigoAtualMorse.length() > 0) {
      finalizarLetraMorse();
    }
  }
  if (mostrandoResultado && agora - instanteResultado >= TEMPO_RESULTADO) {
    proximaPalavra();
  }
}



void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);
  Serial1.setTimeout(20);
  Serial2.begin(9600);      // ESP do controle (so recebe "G;alvo;atual")
  Serial2.setTimeout(20);

  int ID = tela.readID();
  tela.begin(ID);

  tela.setRotation(1);
  tela.fillScreen(TFT_BLACK);

  botao1.setPressHandler(mudar_modo);
  botao2.setPressHandler(desligar_led);
  botao2.setReleaseHandler(ligar_led);

  tela.fillRect(0, 0, 320, 30, TFT_NAVY);
  tela.setCursor(20, 7);
  tela.setTextColor(TFT_WHITE);
  tela.setTextSize(2);
  tela.print("Ground Station Satelite");

  tela.drawRect(5, 36, 155, 95, TFT_WHITE);
  tela.drawRect(165, 36, 155, 95, TFT_WHITE);

  tela.drawLine(90, 83, 150, 83, TFT_CYAN);
  tela.drawLine(90, 83 + 1, 150, 83 + 1, TFT_CYAN);
  tela.fillCircle(120, 83, 3, TFT_WHITE);

  tela.setCursor(10, 135);
  tela.setTextColor(TFT_CYAN);
  tela.setTextSize(1);
  tela.print("Modo: ");

  tela.fillRect(42, 135, 70, 8, TFT_BLACK);
  tela.setCursor(42, 135);
  tela.setTextColor(TFT_WHITE);
  tela.setTextSize(1);
  tela.print("Manual");
  
  tela.setCursor(10, 145);
  tela.setTextColor(TFT_CYAN);
  tela.setTextSize(1);
  tela.print("Yaw: ");

  tela.setCursor(10, 155);
  tela.setTextColor(TFT_CYAN);
  tela.setTextSize(1);
  tela.print("Ang paineis: ");

  tela.setCursor(165, 138);
  tela.setTextColor(TFT_CYAN);
  tela.setTextSize(1);
  tela.print("Energia captada: ");

  tela.setCursor(165, 148);
  tela.setTextColor(TFT_CYAN);
  tela.setTextSize(1);
  tela.print("Energia maxima: ");

  tela.setCursor(80, 170);
  tela.setTextColor(TFT_WHITE);
  tela.setTextSize(1);
  tela.print("Mensagem traduzida:");

  tela.drawRect(10, 182, 300, 40, TFT_WHITE);
  tela.setCursor(20, 193);
  tela.setTextColor(TFT_CYAN);
  tela.setTextSize(2);
  //tela.print("EU SOU UM SATELITE");
  pinMode(sensorMorse, INPUT);
  luzAnterior = (digitalRead(sensorMorse) == LUZ_DETECTADA);
  instanteMudancaMorse = millis();

  atualizarTelaMorse(); // mostra a primeira palavra
}

void loop() {
  botao1.process();
  botao2.process();
  atualizarReceptorMorse();

  if (!modo) {
    int val_pot = analogRead(pot_motor);
    angulo_pot = map(val_pot, 0, 1023, 0, 180);
  }
  unsigned long instante_atual = millis();

  if (instante_atual > instante_anterior + 50) {
    Serial1.print(modo ? 1 : 0);
    Serial1.print(";");
    Serial1.print(estado_led ? 1 : 0);
    Serial1.print(";");
    Serial1.println(angulo_pot);

    instante_anterior = instante_atual;
  }

  if (Serial1.available() > 0) {
    String texto = Serial1.readStringUntil('\n');
    texto.trim();
    int posPontoVirgula = texto.indexOf(';');

    // linha do Mega do satelite (pelo Bluetooth): "angulo;tensao"
    if (posPontoVirgula != -1) {
      int angulo_recebido = texto.substring(0, posPontoVirgula).toInt();
      int energia_atual = texto.substring(posPontoVirgula + 1).toInt();
      
      if (modo) {
        angulo_pot = angulo_recebido;
      }

      int y_grafico = map(constrain(energia_atual, 0, 5000), 0, 5000, 0, 90);
      tela.drawLine(166 + x, 130 - energia_anterior, 166 + x + 2, 130 - y_grafico, TFT_YELLOW);
      x += 2;
      energia_anterior = y_grafico;
      
      if (x > 150) {
        x = 0;
        tela.fillRect(166, 37, 153, 93, TFT_BLACK);
      }

      tela.fillRect(265, 138, 55, 8, TFT_BLACK);
      tela.setCursor(265, 138);
      tela.setTextColor(TFT_WHITE);
      tela.setTextSize(1);
      tela.print(energia_atual);
      tela.print(" mV");

      if (energia_atual > energia_max) {
        energia_max = energia_atual;
        angulo_max = ultimo_angulo_pot;
        tela.fillRect(256, 148, 70, 8, TFT_BLACK);
        tela.setCursor(256, 148);
        tela.setTextColor(TFT_WHITE);
        tela.setTextSize(1);
        tela.print(energia_max);
        tela.print(" mV");
      }
    }
  }

  // linha do giro, mandada pelo ESP do controle pela Serial2: "G;alvo;atual"
  if (Serial2.available() > 0) {
    String texto = Serial2.readStringUntil('\n');
    texto.trim();
    if (texto.startsWith("G;")) {
      int pos2 = texto.indexOf(';', 2);
      if (pos2 != -1) {
        yaw_alvo = texto.substring(2, pos2).toInt();
        yaw_atual = texto.substring(pos2 + 1).toInt();
      }
    }
  }

  if (yaw_atual != ultimo_yaw_atual || yaw_alvo != ultimo_yaw_alvo) {
    tela.fillRect(40, 145, 115, 8, TFT_BLACK);
    tela.setCursor(40, 145);
    tela.setTextColor(TFT_WHITE);
    tela.setTextSize(1);
    tela.print(yaw_atual);
    tela.print(" deg  alvo ");
    tela.print(yaw_alvo);
    ultimo_yaw_atual = yaw_atual;
    ultimo_yaw_alvo = yaw_alvo;

    int cx = 45;
    int cy = 83;
    int raio = 25;
    tela.fillCircle(cx, cy, 27, TFT_WHITE);

    float radAlvo = (yaw_alvo - 90) * PI / 180.0;
    tela.drawLine(cx, cy, cx + (raio * cos(radAlvo)), cy + (raio * sin(radAlvo)), TFT_GREEN);

    float rad = (yaw_atual - 90) * PI / 180.0;
    int x1 = cx + (raio * cos(rad));
    int y1 = cy + (raio * sin(rad));
    tela.drawLine(cx, cy, x1, y1, TFT_RED);
    tela.drawLine(cx, cy + 1, x1, y1 + 1, TFT_RED);
    tela.drawLine(cx, cy - 1, x1, y1 - 1, TFT_RED);
  }

  if (angulo_pot != ultimo_angulo_pot) {
    tela.fillRect(85, 155, 70, 8, TFT_BLACK);
    tela.setCursor(85, 155);
    tela.setTextColor(TFT_WHITE);
    tela.setTextSize(1);
    tela.print(angulo_pot);
    tela.print(" deg");
    ultimo_angulo_pot = angulo_pot;
    
    int cx = 120;
    int cy = 83;
    int raio = 30;
    float rad = (angulo_pot - 90) * PI / 180.0;
    int x1 = cx - (raio * cos(rad));
    int y1 = cy + (raio * sin(rad));
    int x2 = cx + (raio * cos(rad));
    int y2 = cy - (raio * sin(rad));
    tela.fillCircle(cx, cy, 31, TFT_BLACK);
    tela.drawLine(x1, y1, x2, y2, TFT_CYAN);
    tela.drawLine(x1, y1 + 1, x2, y2 + 1, TFT_CYAN);
    tela.fillCircle(cx, cy, 3, TFT_WHITE);
  }
}