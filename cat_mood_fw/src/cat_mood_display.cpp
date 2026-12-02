/*
 * Expressoes do gatinho (ver include/cat_mood_display.h). NAO testado na placa.
 * Suporta ST7789 1.69" e ILI9341 2.8" (chave DISPLAY_TIPO no config).
 * Tudo aqui e desenhado com formas simples (circulos, retangulos, linhas) sobre
 * fundo preto. As medidas sao proporcionais ao tamanho da tela e sao EXEMPLOS:
 * ajustar olhando o display real.
 */
#include <Arduino.h>
#include <SPI.h>
#include <math.h>
#include <string.h>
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
static const uint16_t COR_AGUA_CLARA = RGB565(150, 215, 255); /* brilho da agua nos olhos */
static const uint16_t COR_BLUSH   = RGB565(235, 100, 140);   /* bochechas do rosto feliz */
static const uint16_t COR_BOCA_DENTRO = RGB565(200, 35, 75); /* boca aberta (feliz)      */
static const uint16_t COR_LINGUA  = RGB565(255, 135, 165);
static const uint16_t COR_BIGODE  = RGB565(215, 215, 215);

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

static void traco_grosso(int x0, int y0, int x1, int y1, int raio, uint16_t cor) {
  const int passos = max(abs(x1 - x0), abs(y1 - y0));
  for (int i = 0; i <= passos; i++) {
    tela.fillCircle(x0 + (x1 - x0) * i / max(passos, 1), y0 + (y1 - y0) * i / max(passos, 1), raio, cor);
  }
}

static void olho_x(int x, int y, int r, uint16_t cor) {  /* X grosso (~9 px de espessura) */
  traco_grosso(x - r, y - r, x + r, y + r, 4, cor);
  traco_grosso(x - r, y + r, x + r, y - r, 4, cor);
}

static void gota(int x, int y, int r) {
  tela.fillCircle(x, y + r, r, COR_AGUA);
  tela.fillTriangle(x - r, y + r, x + r, y + r, x, y - r, COR_AGUA);
}

/* Focinho do gato: triangulo rosa de ponta para baixo, igual em todas as carinhas. */
static void focinho(int cx, int y) {
  tela.fillTriangle(cx - 10, y, cx + 10, y, cx, y + 9, COR_BOCA);
}

/* ===== Rosto "sede": olhar pidao, olhos marejados e lagrimas caindo ==========
 * Parte fixa (olhos, sobrancelhas, boca) e desenhada uma vez em
 * desenhar_sede(). Parte animada (brilho dos olhos que treme + gotas que se
 * formam e escorrem) e atualizada por cat_mood_display_animar(), chamada a todo
 * momento no loop(): so mexe em pedacos pequenos da tela, sem travar o resto.
 * NAO testado na placa; a geometria foi conferida num simulador no computador. */
static const uint32_t ANIM_FRAME_MS   = 60;    /* ~16 quadros por segundo  */
static const uint32_t LAGRIMA_PERIODO = 3200;  /* tempo de cada gota (ms)  */
static const uint32_t LAGRIMA_DEFASA  = 1500;  /* gota direita atrasada    */

static int g_ex[2], g_ey, g_r;      /* olhos: centros x, y comum, raio     */
static uint32_t g_ultimo_quadro;
static bool g_brilho_ok[2];
static int g_brilho_xy[2][4];       /* ultimas posicoes: ax, ay, bx, by    */
static bool g_lagrima_ok[2];
static int g_lagrima_box[2][4];     /* ultima area desenhada: x, y, w, h   */

static void olho_pidao(int x, int y, int r) {
  tela.fillCircle(x, y, r, COR_OLHO);                       /* contorno branco */
  for (int dy = r * 45 / 100; dy <= r; dy++) {              /* agua embaixo    */
    int meia = (int)sqrtf((float)(r * r - dy * dy));
    tela.drawFastHLine(x - meia, y + dy, 2 * meia + 1, COR_AGUA_CLARA);
  }
  tela.fillCircle(x, y - r / 10, r * 80 / 100, COR_FUNDO);  /* pupila grande   */
}

/* Sobrancelha triste: ponta de dentro (perto do nariz) mais alta. lado: -1 esq, +1 dir */
static void sobrancelha_triste(int x, int y, int r, int lado) {
  const int fora_x = x + lado * (r + 4), fora_y = y - r - 4;
  const int dentro_x = x - lado * (r * 70 / 100), dentro_y = y - r - 20;
  for (int d = -2; d <= 1; d++) tela.drawLine(fora_x, fora_y + d, dentro_x, dentro_y + d, COR_OLHO);
}

static void desenhar_sede(int w, int h, int olho_esq, int olho_dir, int olho_y, int boca_y, int r) {
  (void)olho_y; (void)r;                 /* olhar pidao usa olhos maiores que os outros rostos */
  r = h * 3 / 16;                        /* raio ~45 px na tela 240x320 (antes ~30) */
  olho_y = h * 35 / 100 + ROSTO_DESLOC_Y;  /* deslocamento do rosto (config_provisoria.h) */
  g_ex[0] = olho_esq; g_ex[1] = olho_dir; g_ey = olho_y; g_r = r;
  olho_pidao(olho_esq, olho_y, r);
  olho_pidao(olho_dir, olho_y, r);
  sobrancelha_triste(olho_esq, olho_y, r, -1);
  sobrancelha_triste(olho_dir, olho_y, r, +1);
  boca_curva(w / 2, boca_y, w / 10, -(h / 18), COR_BOCA);   /* biquinho triste */
  focinho(w / 2, boca_y - h / 18 - 20);
  g_brilho_ok[0] = g_brilho_ok[1] = false;
  g_lagrima_ok[0] = g_lagrima_ok[1] = false;
  g_ultimo_quadro = millis() - ANIM_FRAME_MS;               /* anima ja no 1o loop */
}

/* Dois brilhos brancos dentro da pupila; mexem de leve para o olho "brilhar". */
static void brilhos_olho(int i, uint32_t t) {
  const float fase = i ? 1.7f : 0.0f;
  const int sx = (int)lroundf(1.5f * sinf(t * 0.0042f + fase));
  const int sy = (int)lroundf(1.0f * cosf(t * 0.0031f + fase));
  const int x = g_ex[i], y = g_ey, r = g_r;
  const int ra = max(2, r * 22 / 100), rb = max(2, r * 10 / 100);
  const int pos[4] = {x - r * 30 / 100 + sx, y - r * 40 / 100 + sy,
                      x + r * 28 / 100 - sx, y + r * 18 / 100 - sy};
  if (g_brilho_ok[i]) {
    if (memcmp(pos, g_brilho_xy[i], sizeof(pos)) == 0) return; /* nao mexeu */
    tela.fillCircle(g_brilho_xy[i][0], g_brilho_xy[i][1], ra + 1, COR_FUNDO);
    tela.fillCircle(g_brilho_xy[i][2], g_brilho_xy[i][3], rb + 1, COR_FUNDO);
  }
  tela.fillCircle(pos[0], pos[1], ra, COR_OLHO);
  tela.fillCircle(pos[2], pos[3], rb, COR_OLHO);
  memcpy(g_brilho_xy[i], pos, sizeof(pos));
  g_brilho_ok[i] = true;
}

/* Gota: forma-se embaixo do olho (0 a 45% do ciclo) e depois escorre e some. */
static void lagrima_olho(int i, uint32_t t) {
  const uint32_t ciclo = (t + (i ? LAGRIMA_DEFASA : 0)) % LAGRIMA_PERIODO;
  const float fase = (float)ciclo / (float)LAGRIMA_PERIODO;
  const int lado = i ? 1 : -1;
  const int tx = g_ex[i] + lado * (g_r * 15 / 100);   /* fica quase no meio do olho */
  const int topo = g_ey + g_r + 1;                    /* logo abaixo da borda       */
  int cx = tx, cy, rr;
  bool tem_ponta = false;
  if (fase < 0.45f) {                                  /* inchando */
    rr = 1 + (int)(5.0f * fase / 0.45f);
    cy = topo + rr;
  } else {                                             /* caindo, acelerando */
    const float f = (fase - 0.45f) / 0.55f;
    rr = 6 - (int)(3.0f * f);
    cy = topo + 6 + (int)(52.0f * f * f);
    tem_ponta = true;
  }
  /* apaga o quadro anterior */
  if (g_lagrima_ok[i]) {
    tela.fillRect(g_lagrima_box[i][0], g_lagrima_box[i][1],
                  g_lagrima_box[i][2], g_lagrima_box[i][3], COR_FUNDO);
  }
  tela.fillCircle(cx, cy, rr, COR_AGUA);
  int topo_desenho = cy - rr;
  if (tem_ponta) {                                     /* ponta de gota para cima */
    const int ponta = min(rr * 2, cy - topo);          /* a ponta nunca sobe acima do olho */
    tela.fillTriangle(cx - rr, cy, cx + rr, cy, cx, cy - ponta, COR_AGUA);
    topo_desenho = cy - ponta;
  }
  g_lagrima_box[i][0] = cx - rr - 1;
  g_lagrima_box[i][1] = max(topo_desenho - 1, topo);   /* nunca apaga o olho */
  g_lagrima_box[i][2] = 2 * rr + 3;
  g_lagrima_box[i][3] = (cy + rr + 2) - g_lagrima_box[i][1];
  g_lagrima_ok[i] = true;
}

/* ===== Rosto "feliz": olhos sorridentes ^ ^, bochechas, focinho e boca aberta
 * com lingua. ANIMADO: a boca abre e fecha devagar (sorrindo) e as bochechas
 * pulsam junto. NAO testado na placa. */
static void olho_sorrindo(int x, int y, int R) {  /* arco ^ de ~130 graus */
  for (int a = 205; a <= 335; a += 3) {
    const float rad = a * 0.017453293f;
    tela.fillCircle(x + (int)lroundf(R * cosf(rad)), y + (int)lroundf(R * sinf(rad)), 4, COR_OLHO);
  }
}

static const uint32_t FELIZ_PERIODO = 2600;  /* um sorriso completo (abre e fecha), em ms */

static int g_f_cx, g_f_cy, g_f_Rb;           /* boca: centro do topo e raio (largura)   */
static int g_f_h;                            /* altura da boca desenhada agora (-1 = nada) */
static int g_f_bx[2], g_f_by, g_f_r0, g_f_r; /* bochechas: centros, raio base e atual   */

/* Boca aberta = meia elipse (topo reto) com lingua. Redesenha linha a linha:
 * apaga a linha inteira e logo pinta a boca nova, entao nao pisca. */
static void boca_feliz(int hnew) {
  const int Rb = g_f_Rb, cx = g_f_cx, cy = g_f_cy;
  const int ymax = max(hnew, g_f_h);
  const float dyc = hnew * 0.60f, b = hnew * 0.40f, a = Rb * 0.42f;  /* lingua */
  for (int dy = 0; dy <= ymax; dy++) {
    tela.drawFastHLine(cx - Rb, cy + dy, 2 * Rb + 1, COR_FUNDO);
    if (dy > hnew) continue;
    const float u = (float)dy / (float)hnew;
    const int hw = (int)(Rb * sqrtf(max(0.0f, 1.0f - u * u)));
    tela.drawFastHLine(cx - hw, cy + dy, 2 * hw + 1, COR_BOCA_DENTRO);
    const float v = (dy - dyc) / b;
    if (fabsf(v) < 1.0f) {
      const int tw = min((int)(a * sqrtf(1.0f - v * v)), hw);
      tela.drawFastHLine(cx - tw, cy + dy, 2 * tw + 1, COR_LINGUA);
    }
  }
  g_f_h = hnew;
}

static void bochechas_feliz(int r) {
  for (int i = 0; i < 2; i++) {
    tela.fillCircle(g_f_bx[i], g_f_by, g_f_r0 + 2, COR_FUNDO);
    tela.fillCircle(g_f_bx[i], g_f_by, r, COR_BLUSH);
  }
  g_f_r = r;
}

static void desenhar_feliz(int w, int h, int olho_esq, int olho_dir) {
  const int cx = w / 2;
  const int R = h / 9;                       /* raio do arco dos olhos (~26 px) */
  const int olho_y = h * 36 / 100 + R / 2 + ROSTO_DESLOC_Y;   /* centro do arco */
  olho_sorrindo(olho_esq, olho_y, R);
  olho_sorrindo(olho_dir, olho_y, R);
  g_f_bx[0] = olho_esq; g_f_bx[1] = olho_dir;
  g_f_by = olho_y + R / 2 + 16; g_f_r0 = h / 21;
  bochechas_feliz(g_f_r0);
  const int nariz_y = h * 45 / 100 + ROSTO_DESLOC_Y;
  g_f_Rb = h * 15 / 100;                     /* ~36 px */
  g_f_cx = cx; g_f_cy = nariz_y + 12; g_f_h = -1;
  boca_feliz(g_f_Rb);
  focinho(cx, nariz_y);
  g_ultimo_quadro = millis() - ANIM_FRAME_MS;
}

static void animar_feliz(uint32_t t) {
  const float o = 0.5f - 0.5f * cosf(6.2831853f * (float)(t % FELIZ_PERIODO) / (float)FELIZ_PERIODO); /* 0..1 */
  const int hnew = ((int)(g_f_Rb * (0.55f + 0.45f * o))) & ~1;      /* 55% a 100%, passo de 2 px */
  if (hnew != g_f_h) boca_feliz(hnew);
  const int r = g_f_r0 + (int)(1.5f * o);
  if (r != g_f_r) bochechas_feliz(r);
}

/* ===== Rosto "encharcado": olhos espremidos > <, boquinha ondulada, focinho e
 * CHUVA: seis gotas caem pelos lados do rosto, sem passar por cima dele. NAO testado na placa. */
/* lado = +1: ">" (olho esquerdo, ponta para o centro); lado = -1: "<" (olho direito) */
static void olho_espremido(int x, int y, int braco, int lado) {
  traco_grosso(x - lado * braco, y - braco, x + lado * braco / 2, y, 3, COR_OLHO);
  traco_grosso(x - lado * braco, y + braco, x + lado * braco / 2, y, 3, COR_OLHO);
}

struct Chuva { int x, r; uint16_t periodo, defasa; bool ok; int box[4]; };
static Chuva g_chuva[6];

static void desenhar_encharcado(int w, int h, int olho_esq, int olho_dir, int olho_y, int boca_y) {
  const int braco = h / 11;                           /* ~21 px */
  olho_espremido(olho_esq, olho_y, braco, +1);
  olho_espremido(olho_dir, olho_y, braco, -1);
  focinho(w / 2, boca_y - 22);
  const int meia = w / 8;                             /* boquinha ondulada */
  for (int dx = -meia; dx <= meia; dx += 2) {
    tela.fillCircle(w / 2 + dx, boca_y + (int)lroundf(5.0f * sinf(dx * 0.31f)), 3, COR_BOCA);
  }
  /* colunas de chuva: fora dos olhos (x<~55 e x>~265) e entre olho e boca (x~105 e ~215) */
  const int xs[6] = {w * 5 / 100, w * 12 / 100, w * 33 / 100, w * 95 / 100, w * 88 / 100, w * 67 / 100};
  const int rs[6] = {h / 24, h / 30, h / 34, h / 28, h / 24, h / 32};
  const uint16_t per[6] = {1700, 2100, 1500, 1900, 1600, 2300};
  const uint16_t def[6] = {0, 700, 300, 1100, 500, 1500};
  for (int i = 0; i < 6; i++) { g_chuva[i] = Chuva{xs[i], rs[i], per[i], def[i], false, {0, 0, 0, 0}}; }
  g_ultimo_quadro = millis() - ANIM_FRAME_MS;
}

static void animar_encharcado(uint32_t t) {
  const int h = tela.height();
  for (int i = 0; i < 6; i++) {
    Chuva &c = g_chuva[i];
    const float fase = (float)((t + c.defasa) % c.periodo) / (float)c.periodo;
    const float queda = 0.35f * fase + 0.65f * fase * fase;           /* comeca devagar e acelera */
    const int y = -2 * c.r + (int)((float)(h + 4 * c.r) * queda);      /* y = ponto de cima da gota + r */
    if (c.ok) tela.fillRect(c.box[0], c.box[1], c.box[2], c.box[3], COR_FUNDO);
    gota(c.x, y, c.r);
    const int y0 = max(y - c.r - 1, 0), y1 = min(y + 2 * c.r + 2, h - 1);
    c.box[0] = c.x - c.r - 1; c.box[2] = 2 * c.r + 3;
    c.box[1] = y0; c.box[3] = max(y1 - y0 + 1, 0);
    c.ok = true;
  }
}

/* ===== Rosto de erro: X vermelho grosso que PULSA (claro/escuro) chamando atencao. ===== */
static const uint32_t ERRO_PERIODO = 1400;
static int g_e_ex[2], g_e_ey, g_e_r, g_e_bx, g_e_by, g_e_bw;
static int g_e_nivel;

static uint16_t cor_erro_nivel(int nivel) {  /* 0 = vermelho escuro ... 6 = vermelho vivo */
  return RGB565(110 + (255 - 110) * nivel / 6, 25 + (60 - 25) * nivel / 6, 25 + (60 - 25) * nivel / 6);
}

static void desenhar_erro(int nivel) {
  const uint16_t cor = cor_erro_nivel(nivel);
  olho_x(g_e_ex[0], g_e_ey, g_e_r, cor);
  olho_x(g_e_ex[1], g_e_ey, g_e_r, cor);
  tela.fillRect(g_e_bx, g_e_by, g_e_bw, 8, cor);
  g_e_nivel = nivel;
}

static void animar_erro(uint32_t t) {
  const float p = (float)(t % ERRO_PERIODO) / (float)ERRO_PERIODO;
  const float tri = p < 0.5f ? p * 2.0f : 2.0f - p * 2.0f;
  const int nivel = (int)(tri * 6.0f + 0.5f);
  if (nivel != g_e_nivel) desenhar_erro(nivel);
}

/* ===== Animacao: chamar em todo loop(). Cada rosto cuida do seu quadro. ===== */
void cat_mood_display_animar() {
  if (estado_desenhado < 0) return;
  const uint32_t agora = millis();
  if (agora - g_ultimo_quadro < ANIM_FRAME_MS) return;
  g_ultimo_quadro = agora;
  switch (estado_desenhado) {
    case CM_SEDE:
      for (int i = 0; i < 2; i++) { brilhos_olho(i, agora); lagrima_olho(i, agora); }
      break;
    case CM_FELIZ:      animar_feliz(agora); break;
    case CM_ENCHARCADO: animar_encharcado(agora); break;
    default:            animar_erro(agora); break;
  }
}

void cat_mood_display_mostrar(int32_t estado) {
  if (estado == estado_desenhado) return; /* nada mudou: nao redesenha */
  estado_desenhado = estado;

  const int w = tela.width();
  const int h = tela.height();
  const int olho_esq = w / 2 - w / 4;
  const int olho_dir = w / 2 + w / 4;
  const int olho_y = h * 38 / 100 + ROSTO_DESLOC_Y;
  const int boca_y = h * 68 / 100 + ROSTO_DESLOC_Y;
  const int r = h / 8;

  tela.fillScreen(COR_FUNDO);

  switch (estado) {
    case CM_FELIZ:
      desenhar_feliz(w, h, olho_esq, olho_dir);
      break;
    case CM_SEDE:
      desenhar_sede(w, h, olho_esq, olho_dir, olho_y, boca_y, r);
      break;
    case CM_ENCHARCADO:
      desenhar_encharcado(w, h, olho_esq, olho_dir, olho_y, boca_y);
      break;
    default: /* CM_ERRO */
      g_e_ex[0] = olho_esq; g_e_ex[1] = olho_dir; g_e_ey = olho_y; g_e_r = r;
      g_e_bx = w / 2 - w / 10; g_e_by = boca_y; g_e_bw = w / 5;
      desenhar_erro(6);
      focinho(w / 2, boca_y - 20);
      g_ultimo_quadro = millis() - ANIM_FRAME_MS;
      break;
  }
}
