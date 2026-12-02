/*
 * Cat Mood - firmware da ESP32 (C++ / Arduino). NAO testado na placa.
 *
 * JUNCAO de duas partes:
 *   - Integrante 4 (cat_mood_web.ino): rede Wi-Fi, painel Cat Mood em "/" e JSON
 *     em "/dados". O texto do painel esta em include/pagina_cat_mood.h.
 *   - Integrante 3: leitura do sensor, calibracao, estado (cat_mood_sensor.*,
 *     nivel_umidade.*) e expressoes no LCD (cat_mood_display.*).
 *
 * Pinos, calibracao e limites ficam em include/config_provisoria.h.
 * ThingSpeak: NAO implementado ainda; "nuvem" fica "desligada".
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "cat_mood_display.h"
#include "cat_mood_sensor.h"
#include "config_provisoria.h"
#include "pagina_cat_mood.h"

WebServer server(80);
int leitura = 0;
int umidade = 0;
bool umidadeValida = false;
String estado = "erro";
String mensagem = MSG_SEM_CALIBRACAO;
String nuvem = NUVEM_STATUS;

/* Le o sensor, atualiza as variaveis do painel e o rosto no LCD. */
void atualizarSensor() {
  Cat_Mood_Leitura l = cat_mood_ler();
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

#if !TESTE_ROSTOS
  cat_mood_display_mostrar(l.estado);   /* no modo teste, quem manda no LCD e testeRostos() */
#endif
}

#if TESTE_ROSTOS
/* Passa pelas 4 carinhas sem depender do sensor. BOOT (GPIO0) = proxima carinha. */
static const char *NOMES_ROSTO[] = {"sede", "feliz", "encharcado", "erro"};
static int rostoTeste = -1;
static unsigned long rostoTesteT = 0, botaoT = 0;
static bool botaoAntes = true;

void testeRostos() {
  const unsigned long agora = millis();
  const bool botao = digitalRead(0);                 /* BOOT: LOW quando apertado */
  bool trocar = (rostoTeste < 0);
  if (botaoAntes && !botao && agora - botaoT > 250) { trocar = true; botaoT = agora; }
  botaoAntes = botao;
  if (agora - rostoTesteT >= TESTE_ROSTOS_MS) trocar = true;
  if (!trocar) return;
  rostoTesteT = agora;
  rostoTeste = (rostoTeste + 1) % 4;
  Serial.print("TESTE de rosto: ");
  Serial.println(NOMES_ROSTO[rostoTeste]);
  cat_mood_display_mostrar(rostoTeste);
}
#endif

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
  cat_mood_iniciar();          /* sensor */
  cat_mood_display_iniciar();  /* LCD */
#if TESTE_ROSTOS
  pinMode(0, INPUT_PULLUP);    /* botao BOOT */
#endif

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_AP_SSID)) { /* rede aberta, conforme o sketch da Integrante 4 */
    Serial.println("Falha ao iniciar a rede Cat Mood.");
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
#if TESTE_ROSTOS
  testeRostos();
#endif
  cat_mood_display_animar();   /* animacao do rosto atual */
  const unsigned long agora = millis();
  if (agora - ultimaLeitura >= INTERVALO_LEITURA_MS) {
    ultimaLeitura = agora;
    atualizarSensor();
  }
  delay(1);
}
