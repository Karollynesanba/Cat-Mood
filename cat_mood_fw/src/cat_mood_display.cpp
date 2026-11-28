/*
 * Expressoes do gatinho (ver include/cat_mood_display.h). NAO testado na placa.
 * Suporta ST7789 1.69" e ILI9341 2.8" (chave DISPLAY_TIPO no config).
 * Tudo aqui e desenhado com formas simples (circulos, retangulos, linhas) sobre
 * fundo preto. As medidas sao proporcionais ao tamanho da tela e sao EXEMPLOS:
 * ajustar olhando o display real.
 */
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include "cat_mood_display.h"
#include "config_provisoria.h"

/* Escolha do display em config_provisoria.h (DISPLAY_TIPO). As duas
   bibliotecas usam a mesma API de desenho (Adafruit GFX). */
#if DISPLAY_TIPO == 1
#include <Adafruit_ST7789.h>
#else
#include <Adafruit_ILI9341.h>
#endif

/* Cor em RGB565 a partir de R,G,B (0-255) */
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

static const uint16_t COR_FUNDO = RGB565(0, 0, 0);
static const uint16_t COR_OLHO = RGB565(255, 255, 255);
static const uint16_t COR_BOCA = RGB565(255, 120, 180);  /* rosa (EXEMPLO) */
static const uint16_t COR_AGUA = RGB565(60, 170, 255);
static const uint16_t COR_ERRO = RGB565(255, 60, 60);

/* SPI por hardware nos pinos padrao da ESP32 (SCK=18, MOSI=23). */
#if DISPLAY_TIPO == 1
static Adafruit_ST7789 tela(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
#else
static Adafruit_ILI9341 tela(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
#endif
static int32_t estado_desenhado = -1;

void cat_mood_display_iniciar() {
  if (PIN_TFT_BL >= 0) {
    pinMode(PIN_TFT_BL, OUTPUT);
    digitalWrite(PIN_TFT_BL, HIGH);
  }
#if DISPLAY_TIPO == 1
  /* init(240, 280) ja trata o deslocamento da imagem do painel 1.69". */
  tela.init(DISPLAY_LARGURA, DISPLAY_ALTURA);
#else
  tela.begin(); /* ILI9341: 240x320 fixo na biblioteca */
#endif
  tela.setRotation(DISPLAY_ROTACAO);
  tela.fillScreen(COR_FUNDO);
  estado_desenhado = -1;
}

/* Boca em curva (parabola) desenhada com bolinhas.
   altura > 0: sorriso (pontas para cima); altura < 0: boca triste. */
static void boca_curva(int cx, int cy, int meia_largura, int altura, uint16_t cor) {
  for (int dx = -meia_largura; dx <= meia_largura; dx += 2) {
    int y = cy + altura - (altura * dx * dx) / (meia_largura * meia_largura);
    tela.fillCircle(cx + dx, y, 3, cor);
  }
}

static void olho_aberto(int x, int y, int r) {
  tela.fillCircle(x, y, r, COR_OLHO);
  tela.fillCircle(x, y, r / 2, COR_FUNDO); /* pupila */
}

static void olho_cansado(int x, int y, int r) { /* meio fechado */
  tela.fillCircle(x, y, r, COR_OLHO);
  tela.fillRect(x - r, y - r, 2 * r + 1, r, COR_FUNDO); /* tampa a metade de cima */
}

static void olho_x(int x, int y, int r) {
  for (int d = -1; d <= 1; d++) {
    tela.drawLine(x - r, y - r + d, x + r, y + r + d, COR_ERRO);
    tela.drawLine(x - r, y + r + d, x + r, y - r + d, COR_ERRO);
  }
}

static void gota(int x, int y, int r) {
  tela.fillCircle(x, y + r, r, COR_AGUA);
  tela.fillTriangle(x - r, y + r, x + r, y + r, x, y - r, COR_AGUA);
}

void cat_mood_display_mostrar(int32_t estado) {
  if (estado == estado_desenhado) return; /* nada mudou: nao redesenha */
  estado_desenhado = estado;

  const int w = tela.width();
  const int h = tela.height();
  const int olho_esq = w / 2 - w / 4;
  const int olho_dir = w / 2 + w / 4;
  const int olho_y = h * 38 / 100;
  const int boca_y = h * 68 / 100;
  const int r = h / 8;

  tela.fillScreen(COR_FUNDO);

  switch (estado) {
    case CM_FELIZ:
      olho_aberto(olho_esq, olho_y, r);
      olho_aberto(olho_dir, olho_y, r);
      boca_curva(w / 2, boca_y, w / 6, h / 10, COR_BOCA);
      break;
    case CM_SEDE:
      olho_cansado(olho_esq, olho_y, r);
      olho_cansado(olho_dir, olho_y, r);
      boca_curva(w / 2, boca_y, w / 8, -(h / 14), COR_BOCA);
      gota(olho_dir + r + 12, olho_y - r, h / 22);
      break;
    case CM_ENCHARCADO:
      olho_aberto(olho_esq, olho_y, r + 6);
      olho_aberto(olho_dir, olho_y, r + 6);
      tela.fillCircle(w / 2, boca_y, h / 12, COR_BOCA); /* boca em "O" */
      tela.fillCircle(w / 2, boca_y, h / 20, COR_FUNDO);
      gota(olho_esq - r - 14, olho_y + r, h / 22);
      gota(olho_dir + r + 14, olho_y + r, h / 22);
      break;
    default: /* CM_ERRO */
      olho_x(olho_esq, olho_y, r);
      olho_x(olho_dir, olho_y, r);
      tela.fillRect(w / 2 - w / 10, boca_y, w / 5, 6, COR_ERRO);
      break;
  }
}
