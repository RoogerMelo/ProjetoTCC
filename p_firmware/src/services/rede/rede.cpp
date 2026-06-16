#include "services/rede/rede.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config/constants.h"
#include "config/secrets.h"

using namespace Constants;
using namespace Secrets;

namespace {

unsigned long g_ultimaTentativaReconexaoMs = 0;
unsigned long g_ultimoWifiOkMs = 0;
uint8_t g_falhasConsecutivas = 0;

void iniciarConexaoWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  g_ultimaTentativaReconexaoMs = millis();
}

} 

namespace RedeService {

void conectarWiFi() {
  Serial.println();
  Serial.print("Conectando ao Wi-Fi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  WiFi.disconnect(true);
  unsigned long reinicioWiFiMs = millis();
  while (millis() - reinicioWiFiMs < 500) {
    yield();
  }

  iniciarConexaoWiFi();

  unsigned long inicio = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - inicio < TIMEOUT_CONEXAO_WIFI_MS) {
    Serial.print(".");
    unsigned long esperaMs = millis();
    while (millis() - esperaMs < 500) {
      yield();
    }
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi conectado.");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("RSSI: ");
    Serial.println(WiFi.RSSI());

    g_falhasConsecutivas = 0;
    g_ultimoWifiOkMs = millis();
    WiFi.setSleep(true);
  } else {
    g_falhasConsecutivas++;
    Serial.print("Falha ao conectar. Status: ");
    Serial.println(WiFi.status());
  }
}

bool garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    g_ultimoWifiOkMs = millis();
    g_falhasConsecutivas = 0;
    return true;
  }

  unsigned long agora = millis();
  if (g_ultimaTentativaReconexaoMs != 0 &&
      agora - g_ultimaTentativaReconexaoMs < INTERVALO_RECONEXAO_WIFI_MS) {
    return false;
  }

  Serial.println("Wi-Fi desconectado. Tentando reconectar...");

  if (g_falhasConsecutivas >= MAX_FALHAS_WIFI_ANTES_DE_REINICIAR_CONEXAO) {
    WiFi.disconnect(true);
    unsigned long esperaDesconexaoMs = millis();
    while (millis() - esperaDesconexaoMs < 100) {
      yield();
    }
  }

  iniciarConexaoWiFi();

  return WiFi.status() == WL_CONNECTED;
}

void atualizar() {
  if (WiFi.status() == WL_CONNECTED) {
    g_ultimoWifiOkMs = millis();
    return;
  }

  if (g_ultimoWifiOkMs != 0 && millis() - g_ultimoWifiOkMs >= TEMPO_FALHA_REDE_PROLONGADA_MS) {
    garantirWiFi();
    g_ultimoWifiOkMs = millis();
    return;
  }

  garantirWiFi();
}

bool estaConectado() {
  return WiFi.status() == WL_CONNECTED;
}

long obterRssi() {
  return WiFi.RSSI();
}

} 
