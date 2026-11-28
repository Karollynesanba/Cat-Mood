// Teste no PC (sem placa) da logica de umidade.
// Compilar e rodar:  g++ -std=c++17 -I../include test_nivel.cpp ../src/nivel_umidade.cpp -o test_nivel && ./test_nivel
// Os numeros de calibracao abaixo sao ABSTRATOS (so para testar a conta), nao do sensor real.
#include <cstdio>
#include "nivel_umidade.h"

static int falhas = 0, total = 0;
static void confere(const char *nome, long obtido, long esperado) {
  total++;
  if (obtido != esperado) {
    falhas++;
    printf("FALHA %s: obtido %ld, esperado %ld\n", nome, obtido, esperado);
  }
}

int main() {
  // sensor que DESCE quando fica mais umido: seco=3000, umido=1000
  confere("desce seco", calcular_nivel(3000, 3000, 1000), 0);
  confere("desce meio", calcular_nivel(2000, 3000, 1000), 50);
  confere("desce umido", calcular_nivel(1000, 3000, 1000), 100);
  confere("desce clamp baixo", calcular_nivel(4000, 3000, 1000), 0);
  confere("desce clamp alto", calcular_nivel(500, 3000, 1000), 100);
  // sensor que SOBE quando fica mais umido: seco=1000, umido=3000
  confere("sobe seco", calcular_nivel(1000, 1000, 3000), 0);
  confere("sobe meio", calcular_nivel(2000, 1000, 3000), 50);
  confere("sobe umido", calcular_nivel(3000, 1000, 3000), 100);
  confere("sobe clamp baixo", calcular_nivel(0, 1000, 3000), 0);
  confere("sobe clamp alto", calcular_nivel(4095, 1000, 3000), 100);
  // nao calibrado e arredondamento
  confere("nao calibrado", calcular_nivel(2000, 0, 0), -1);
  confere("truncamento", calcular_nivel(1, 0, 3), 33);

  // estados com limites 30 e 70 (informados pela Integrante 4)
  confere("erro", classificar_estado(-1, 30, 70), CM_ERRO);
  confere("0 -> sede", classificar_estado(0, 30, 70), CM_SEDE);
  confere("30 -> sede (<=)", classificar_estado(30, 30, 70), CM_SEDE);
  confere("31 -> feliz", classificar_estado(31, 30, 70), CM_FELIZ);
  confere("69 -> feliz", classificar_estado(69, 30, 70), CM_FELIZ);
  confere("70 -> encharcado (>=)", classificar_estado(70, 30, 70), CM_ENCHARCADO);
  confere("100 -> encharcado", classificar_estado(100, 30, 70), CM_ENCHARCADO);
  confere("limites iguais", classificar_estado(50, 50, 50), CM_SEDE);

  // calibracao valida (diferenca minima 50, como no sketch da Integrante 4)
  confere("calib 3000/1000", calibracao_valida(3000, 1000, 50), 1);
  confere("calib 1000/3000", calibracao_valida(1000, 3000, 50), 1);
  confere("calib iguais", calibracao_valida(1000, 1000, 50), 0);
  confere("calib 0/0", calibracao_valida(0, 0, 50), 0);
  confere("calib dif 49", calibracao_valida(100, 149, 50), 0);
  confere("calib dif 50", calibracao_valida(100, 150, 50), 1);
  confere("calib dif 50 invertida", calibracao_valida(150, 100, 50), 1);

  printf("%d casos, %d falhas\n", total, falhas);
  return falhas ? 1 : 0;
}
