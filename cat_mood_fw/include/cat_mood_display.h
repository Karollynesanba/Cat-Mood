#pragma once
/*
 * Expressoes do gatinho no LCD ILI9341 2.8" 240x320 (padrao) ou ST7789 1.69"
 * (chave DISPLAY_TIPO). NAO testado na placa. Usa a Adafruit GFX + biblioteca do
 * controlador.
 *
 * CONFIRMAR: pinos (config_provisoria.h) e se a biblioteca e permitida.
 * TESTAR NA TELA: posicoes, tamanhos e cores sao EXEMPLOS.
 */
#include <stdint.h>
#include "nivel_umidade.h"

void cat_mood_display_iniciar();                  /* chamar uma vez no setup() */
void cat_mood_display_mostrar(int32_t estado);    /* Cat_Mood_Estado; so redesenha se mudou */
void cat_mood_display_animar();                    /* chamar em todo loop(): anima o rosto "sede" */
