/*
 * CatMood / CatPop - firmware da ESP32 (C++ / Arduino). NAO testado na placa.
 *
 * JUNCAO de duas partes:
 *   - Integrante 4 (moodcat_web.ino): rede Wi-Fi, painel CatPop em "/" e JSON
 *     em "/dados". O texto do painel esta em include/pagina_catpop.h.
 *   - Integrante 3: leitura do sensor, calibracao, estado (catmood_sensor.*,
 *     nivel_umidade.*) e expressoes no LCD (catmood_display.*).
 *
 * Pinos, calibracao e limites ficam em include/config_provisoria.h.
 * ThingSpeak: NAO implementado ainda; "nuvem" fica "desligada".
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "catmood_display.h"
#include "catmood_sensor.h"
#include "config_provisoria.h"
#include "pagina_catpop.h"

WebServer server(80);
int leitura = 0;
int umidade = 0;
bool umidadeValida = false;
String estado = "erro";
String mensagem = MSG_SEM_CALIBRACAO;
String nuvem = NUVEM_STATUS;

/* Le o sensor, atualiza as variaveis do painel e o rosto no LCD. */
void atualizarSensor() {
  CatMoodLeitura l = catmood_ler();
  leitura = l.leitura;
  umidadeValida = (l.umidade >= 0);
  umidade = umidadeValida ? l.umidade : 0;
  estado = l.nome_estado;

  /* Textos dos estados: os mesmos do sketch da Integrante 4. */
  switch (l.estado) {
    case CM_SEDE:       mensagem = "Preciso de água! Encha o reservatório."; break;
    case CM_ENCHARCADO: mensagem = "Água demais! Espere secar."; break;
    case CM_FELIZ:      mensagem = "Solo no ponto certo."; break;
    default:            mensagem = l.mensagem; break; /* erro: motivo */
  }

  /* Monitor Serial (115200): serve para anotar a leitura na calibracao. */
  Serial.print("leitura=");
  Serial.print(leitura);
  Serial.print(" umidade=");
  Serial.print(umidadeValida ? String(umidade) : String("null"));
  Serial.print(" estado=");
  Serial.println(estado);

  catmood_display_mostrar(l.estado);
}

/* Escapa textos para produzir JSON valido (da Integrante 4). */
String textoJson(const String& texto) {
  String resultado = "\"";
  for (size_t i = 0; i < texto.length(); ++i) {
    const unsigned char c = texto[i];
    if (c == '"' || c == '\\') {
      resultado += '\\';
      resultado += char(c);
    } else if (c < 0x20) {
      char escape[7];
      snprintf(escape, sizeof(escape), "\\u%04x", unsigned(c));
      resultado += escape;
    } else {
      resultado += char(c);
    }
  }
  resultado += '"';
  return resultado;
}

void handleRaiz() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", PAGINA);
}

void handleDados() {
  String json;
  json.reserve(320);
  json = "{\"umidade\":";
  json += umidadeValida ? String(umidade) : String("null");
  json += ",\"leitura\":" + String(leitura);
  json += ",\"estado\":" + textoJson(estado);
  json += ",\"mensagem\":" + textoJson(mensagem);
  json += ",\"nuvem\":" + textoJson(nuvem);
  json += ",\"uptime\":" + String(millis() / 1000);
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json; charset=utf-8", json);
}

void setup() {
  Serial.begin(115200);
  catmood_iniciar();          /* sensor */
  catmood_display_iniciar();  /* LCD */

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_AP_SSID)) { /* rede aberta, conforme o sketch da Integrante 4 */
    Serial.println("Falha ao iniciar a rede CatPop.");
  }
  atualizarSensor();
  server.on("/", HTTP_GET, handleRaiz);
  server.on("/dados", HTTP_GET, handleDados);
  server.onNotFound([]() {
    server.send(404, "text/plain; charset=utf-8", "Nao encontrado");
  });
  server.begin();
  Serial.print("Rede aberta: ");
  Serial.println(WIFI_AP_SSID);
  Serial.print("Abra http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  static unsigned long ultimaLeitura = millis();
  server.handleClient();
  const unsigned long agora = millis();
  if (agora - ultimaLeitura >= INTERVALO_LEITURA_MS) {
    ultimaLeitura = agora;
    atualizarSensor();
  }
  delay(1);
}
