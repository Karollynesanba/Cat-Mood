#include "nivel_umidade.h"

int32_t calcular_nivel(int32_t raw, int32_t raw_seco, int32_t raw_umido) {
  int64_t divisor = (int64_t)raw_umido - raw_seco;
  if (divisor == 0) return -1; /* nao calibrado */

  /* A divisao inteira do C++ arredonda em direcao a zero. */
  int64_t nivel = ((int64_t)raw - raw_seco) * 100 / divisor;
  if (nivel < 0) nivel = 0;
  if (nivel > 100) nivel = 100;
  return (int32_t)nivel;
}

int32_t calcular_nivel_4pontos(int32_t raw, int32_t raw_seco, int32_t raw_lim_sede,
                               int32_t raw_lim_encharcado, int32_t raw_umido) {
  if (!(raw_seco > raw_lim_sede && raw_lim_sede > raw_lim_encharcado &&
        raw_lim_encharcado > raw_umido)) {
    return -1; /* pontos fora de ordem */
  }
  if (raw >= raw_seco) return 0;
  if (raw <= raw_umido) return 100;
  /* reta entre dois pontos: nivel_a + (raw_a - raw) * (nivel_b - nivel_a) / (raw_a - raw_b) */
  if (raw >= raw_lim_sede) {
    return (int32_t)(((int64_t)(raw_seco - raw) * 30) / (raw_seco - raw_lim_sede));
  }
  if (raw >= raw_lim_encharcado) {
    return (int32_t)(30 + ((int64_t)(raw_lim_sede - raw) * 40) / (raw_lim_sede - raw_lim_encharcado));
  }
  return (int32_t)(70 + ((int64_t)(raw_lim_encharcado - raw) * 30) / (raw_lim_encharcado - raw_umido));
}

int32_t classificar_estado(int32_t nivel, int32_t limite_sede,
                           int32_t limite_encharcado) {
  if (nivel < 0) return CM_ERRO;
  if (nivel <= limite_sede) return CM_SEDE;
  if (nivel >= limite_encharcado) return CM_ENCHARCADO;
  return CM_FELIZ;
}

bool calibracao_valida(int32_t raw_seco, int32_t raw_umido, int32_t diferenca_minima) {
  int64_t diferenca = (int64_t)raw_umido - raw_seco;
  if (diferenca < 0) diferenca = -diferenca;
  return diferenca >= diferenca_minima && diferenca > 0;
}
