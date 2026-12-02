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

  // escala de 4 pontos (seco 1912, sede 1500, encharcado 600, umido 535)
  confere("4p seco", calcular_nivel_4pontos(1912, 1912, 1500, 600, 535), 0);
  confere("4p acima do seco", calcular_nivel_4pontos(2500, 1912, 1500, 600, 535), 0);
  confere("4p lim sede = 30", calcular_nivel_4pontos(1500, 1912, 1500, 600, 535), 30);
  confere("4p 950 -> ok", calcular_nivel_4pontos(950, 1912, 1500, 600, 535), 54);
  confere("4p 780 -> ok", calcular_nivel_4pontos(780, 1912, 1500, 600, 535), 62);
  confere("4p lim encharcado = 70", calcular_nivel_4pontos(600, 1912, 1500, 600, 535), 70);
  confere("4p umido", calcular_nivel_4pontos(535, 1912, 1500, 600, 535), 100);
  confere("4p abaixo do umido", calcular_nivel_4pontos(300, 1912, 1500, 600, 535), 100);
  confere("4p fora de ordem", calcular_nivel_4pontos(900, 1912, 600, 1500, 535), -1);
  confere("4p 780 e feliz", classificar_estado(calcular_nivel_4pontos(780, 1912, 1500, 600, 535), 30, 70), CM_FELIZ);
  confere("4p 950 e feliz", classificar_estado(calcular_nivel_4pontos(950, 1912, 1500, 600, 535), 30, 70), CM_FELIZ);
  confere("4p 1912 e sede", classificar_estado(calcular_nivel_4pontos(1912, 1912, 1500, 600, 535), 30, 70), CM_SEDE);
  confere("4p 1600 e sede", classificar_estado(calcular_nivel_4pontos(1600, 1912, 1500, 600, 535), 30, 70), CM_SEDE);
  confere("4p 600 e encharcado", classificar_estado(calcular_nivel_4pontos(600, 1912, 1500, 600, 535), 30, 70), CM_ENCHARCADO);
  confere("4p 535 e encharcado", classificar_estado(calcular_nivel_4pontos(535, 1912, 1500, 600, 535), 30, 70), CM_ENCHARCADO);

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
