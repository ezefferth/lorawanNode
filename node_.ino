#include "config.h"
#include "EEPROM.h"
#include <SPI.h>

#define BTN_BRADI D0
#define BTN_TAQUI D1
#define BTN_ARRIT D2

#define TOTAL_AMOSTRAS 50

// Variáveis para controle de clique (evitar envios repetidos)
bool btn1_antigo = HIGH;
bool btn2_antigo = HIGH;
bool btn3_antigo = HIGH;

// ============================================================================

uint64_t joinEUI = RADIOLIB_LORAWAN_JOIN_EUI;
uint64_t devEUI = RADIOLIB_LORAWAN_DEV_EUI;
uint8_t appKey[16] = { RADIOLIB_LORAWAN_APP_KEY };
uint8_t nwkKey[16] = { RADIOLIB_LORAWAN_NWK_KEY };

// Definições iniciais de conexão
const LoRaWANBand_t Region = AU915;
const uint8_t subBand = 2;

SX1262 radio = new Module(41, 39, 42, 40);
LoRaWANNode node(&radio, &Region, subBand);

// ============================================================================



void enviarEvento(uint8_t tipoEvento) {

  int16_t amostras[TOTAL_AMOSTRAS];

  // Gera valores aleatórios 1200-1800
  for (int i = 0; i < TOTAL_AMOSTRAS; i++) {
    amostras[i] = random(1200, 1801);
  }

  // Payload:
  // 1 flag + 50 amostras
  uint8_t payload[(TOTAL_AMOSTRAS + 1) * 2];

  // Primeiro inteiro = tipoEvento
  payload[0] = tipoEvento >> 8;
  payload[1] = tipoEvento & 0xFF;

  // Demais amostras
  for (int i = 0; i < TOTAL_AMOSTRAS; i++) {
    payload[2 + (i * 2)] = amostras[i] >> 8;
    payload[3 + (i * 2)] = amostras[i] & 0xFF;
  }

  Serial.println("Enviando evento...");
  int16_t status = node.sendReceive(payload, sizeof(payload), LORAWAN_UPLINK_USER_PORT);

  if (status == RADIOLIB_ERR_NONE) {
    Serial.println("Envio OK!");
  } else {
    Serial.printf("Erro envio: %s\n", stateDecode(status).c_str());
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  // Configura os botões com Pull-up interno
  pinMode(BTN_BRADI, INPUT_PULLUP);
  pinMode(BTN_TAQUI, INPUT_PULLUP);
  pinMode(BTN_ARRIT, INPUT_PULLUP);

  // 1️⃣ Inicializa rádio
  int16_t state = radio.begin();
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("Erro rádio: %d\n", state);
    while (true)
      ;
  }

  // 2️⃣ Configura OTAA
  node.beginOTAA(joinEUI, devEUI, nwkKey, appKey);

  Serial.println("🔌 Conectando ao ChirpStack...");

  // 3️⃣ Espera até conectar
  while (node.activateOTAA() != RADIOLIB_LORAWAN_NEW_SESSION) {
    Serial.println("🔄 Tentando novamente...");
    delay(10000);
  }

  Serial.println("✅ Conectado ao ChirpStack!");

  // 4️⃣ Configura classe e datarate
  node.setADR(false);
  node.setDutyCycle(false);
  node.setClass(RADIOLIB_LORAWAN_CLASS_A);  // recomendo Classe A
  node.setDatarate(5);
}

void loop() {
  // Leitura atual dos botões
  bool btn1_agora = digitalRead(BTN_BRADI);
  bool btn2_agora = digitalRead(BTN_TAQUI);
  bool btn3_agora = digitalRead(BTN_ARRIT);

  // Lógica para enviar apenas na "descida" (quando aperta)
  if (btn1_agora == LOW && btn1_antigo == HIGH) {
    Serial.println("Botão 1: Bradicardia detectada");
    enviarEvento(1);
    delay(200);  // Debounce simples
  }

  if (btn2_agora == LOW && btn2_antigo == HIGH) {
    Serial.println("Botão 2: Taquicardia detectada");
    enviarEvento(2);
    delay(200);
  }

  if (btn3_agora == LOW && btn3_antigo == HIGH) {
    Serial.println("Botão 3: Arritmia detectada");
    enviarEvento(3);
    delay(200);
  }

  // Atualiza os estados antigos para a próxima volta do loop
  btn1_antigo = btn1_agora;
  btn2_antigo = btn2_agora;
  btn3_antigo = btn3_agora;
}