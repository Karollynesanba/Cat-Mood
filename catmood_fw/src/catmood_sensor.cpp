/*
 * Modulo do sensor (ver include/catmood_sensor.h). NAO testado na placa.
 */
#include <Arduino.h>
#include "catmood_sensor.h"
#include "config_provisoria.h"

/* Mesma ordem do enum CatMoodEstado */
static const char *NOMES_ESTADO[] = {"sede", "feliz", "encharcado", "erro"};

void catmood_iniciar() {
  pinMode(PIN_SENSOR_UMIDADE, INPUT);
  analogReadResolution(12);
}

static int32_t ler_bruto_medio() {
  uint32_t soma = 0;
  for (int i = 0; i < AMOSTRAS_POR_LEITURA; i++) {
    soma += analogRead(PIN_SENSOR_UMIDADE);
    delay(2);
  }
  return (int32_t)(soma / AMOSTRAS_POR_LEITURA);
}

CatMoodLeitura catmood_ler() {
  CatMoodLeitura r;
  r.leitura = ler_bruto_medio();
  r.umidade = -1;
  r.mensagem = "";

  bool leitura_valida = (r.leitura > 0 && r.leitura < ADC_MAX_12BITS); /* TESTAR */

  if (!calibracao_valida(RAW_SECO, RAW_UMIDO, CALIBRACAO_MIN_DIFERENCA)) {
    r.estado = CM_ERRO;
    r.mensagem = MSG_SEM_CALIBRACAO;
  } else if (!leitura_valida) {
    r.estado = CM_ERRO;
    r.mensagem = MSG_FALHA_LEITURA;
  } else {
    int32_t nivel = calcular_nivel(r.leitura, RAW_SECO, RAW_UMIDO);
    r.umidade = nivel;
    r.estado = classificar_estado(nivel, LIMITE_SEDE, LIMITE_ENCHARCADO);
  }
  r.nome_estado = NOMES_ESTADO[r.estado];
  return r;
}
