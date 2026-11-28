#pragma once
/*
 * Modulo do sensor do CatMood: le o ADC, usa nivel_umidade.cpp e devolve os
 * dados prontos. NAO usa Wi-Fi; o main.cpp junta isto com o servidor web e o
 * painel da Integrante 4. Status: NAO testado na placa.
 */
#include <stddef.h>
#include <stdint.h>
#include "nivel_umidade.h" /* enum CatMoodEstado e a logica de nivel/estado */

struct CatMoodLeitura {
  int32_t leitura;          /* valor bruto do ADC (media de varias amostras) */
  int32_t umidade;          /* 0..100 RELATIVO a calibracao; -1 se erro/nao calibrado */
  int32_t estado;           /* CatMoodEstado */
  const char *nome_estado;  /* "sede" | "feliz" | "encharcado" | "erro" */
  const char *mensagem;     /* "" nos 3 primeiros estados; texto no erro */
};

void catmood_iniciar();             /* chamar uma vez no setup(): configura o ADC */
CatMoodLeitura catmood_ler();       /* le o sensor agora (~35 ms) */
