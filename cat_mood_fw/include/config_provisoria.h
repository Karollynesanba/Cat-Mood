#pragma once
/*
 * ============================================================================
 *  CONFIGURACAO PROVISORIA - NADA AQUI FOI CONFIRMADO
 *  Cada item marcado "CONFIRMAR" precisa ser validado antes de ligar a placa.
 * ============================================================================
 */

/* ---- Pinos (CONFIRMAR COM A INTEGRANTE 2; so a pinagem real vale) ---------
 * Escolhi GPIOs "seguros" so para ter um valor de partida: evitei os pinos
 * 6-11 (flash) e 0, 2, 12, 15 (pinos de boot).                              */
#define PIN_SENSOR_UMIDADE   34  /* CONFIRMAR. 34 e um pino ADC1 (so entrada).
                                    O ADC2 nao funciona com Wi-Fi ligado.    */

/* Display (ST7789 ou ILI9341; usado por cat_mood_display.cpp).
 * SCK e MOSI NAO sao escolhidos no codigo: o SPI "padrao" da ESP32 usa
 * GPIO18 (SCK) e GPIO23 (MOSI). A Integrante 2 precisa ter ligado ai.        */
#define PIN_TFT_SCK          18  /* CONFIRMAR: fixo pelo SPI padrao */
#define PIN_TFT_MOSI         23  /* CONFIRMAR: fixo pelo SPI padrao (SDA do modulo) */
#define PIN_TFT_CS            5  /* CONFIRMAR (se o modulo nao tem CS, usar -1) */
#define PIN_TFT_DC           27  /* proposto pela Integrante 2; CONFIRMAR na montagem */
#define PIN_TFT_RST           4  /* proposto pela Integrante 2; CONFIRMAR na montagem */
#define PIN_TFT_BL           32  /* proposto pela Integrante 2; CONFIRMAR (backlight; -1 se ligado direto no 3V3).
                                    Nao usar o GPIO19: e o MISO do SPI padrao.  */

/* QUAL DISPLAY ESTA MONTADO? (CONFIRMAR com a Integrante 2, olhando o modulo)
 *   1 = ST7789 1.69" 240x280 (display do plano original)
 *   2 = ILI9341 2.8"  240x320 (anuncio informado depois; sem touch)
 * Padrao 2 so porque foi o ultimo informado. Trocar o numero e recompilar.
 * Dados dos dois vem da descricao dos vendedores (nao conferidos no modulo).
 * ILI9341: LED = backlight (PIN_TFT_BL); SDO/MISO nao e usado; pinos T_*
 * (touch) ficam sem ligacao.                                                */
#define DISPLAY_TIPO          2

#if DISPLAY_TIPO == 1
#define DISPLAY_LARGURA     240
#define DISPLAY_ALTURA      280
#else
#define DISPLAY_LARGURA     240
#define DISPLAY_ALTURA      320
#endif

#define DISPLAY_ROTACAO       1  /* CONFIRMAR/TESTAR: 1 ou 3 = horizontal; troque
                                    se o rosto aparecer de cabeca para baixo  */

/* ---- Calibracao (MEDIR NA PLACA - nao ha valores validos ainda) ------------
 * Enquanto RAW_SECO == RAW_UMIDO, o firmware informa "nao calibrado".       */
#define RAW_SECO              0  /* MEDIR: leitura bruta com o solo seco  */
#define RAW_UMIDO             0  /* MEDIR: leitura bruta com o solo umido */
#define CALIBRACAO_MIN_DIFERENCA 50 /* os dois pontos precisam diferir de pelo
                                       menos isto (regra da Integrante 4)     */

/* ---- Limites de estado, na escala 0..100 da calibracao (EXEMPLOS) ---------
 * Estados do painel da Integrante 4: sede / feliz / encharcado.             */
#define LIMITE_SEDE          30  /* informado pela Integrante 4; CONFIRMAR se no 30 exato e sede (<=) ou feliz (<) */
#define LIMITE_ENCHARCADO    70  /* informado pela Integrante 4; CONFIRMAR se no 70 exato e encharcado (>=) ou feliz (>) */

/* ---- Campo "mensagem" (so no estado de erro) ---------------------------------
 * Nos estados sede/feliz/encharcado os textos vem do sketch da Integrante 4
 * (ficam em main.cpp). No erro o painel mostra a mensagem recebida.          */
#define MSG_SEM_CALIBRACAO  "Sensor sem calibração."      /* igual ao sketch da Integrante 4 */
#define MSG_FALHA_LEITURA   "Leitura fora da faixa. Verifique o sensor." /* igual ao sketch da Integrante 4 */

/* ---- Campo "nuvem" (ThingSpeak e OPCIONAL; ainda NAO implementado) --------
 * O painel mostra o texto como recebido. Valores previstos pela Integrante 4:
 * "desligada", "sem internet", "enviado", "erro <codigo>".                  */
#define NUVEM_STATUS    "desligada"

/* ---- Leitura ------------------------------------------------------------ */
#define AMOSTRAS_POR_LEITURA 16  /* media simples para reduzir ruido (EXEMPLO) */
#define INTERVALO_LEITURA_MS 1000

/* Criterio provisorio de "falha de leitura" (TESTAR NA PLACA):
 * 0 ou 4095 = entrada em curto/saturada. Pode nao detectar fio solto.       */
#define ADC_MAX_12BITS     4095

/* ---- Wi-Fi (conforme o sketch da Integrante 4) --------------------------------
 * A ESP32 cria a rede ABERTA "Cat Mood" ("conforme combinado", segundo o
 * sketch). O celular conecta nela e abre http://192.168.4.1 (CONFERIR o IP
 * na serial). Se o grupo decidir usar senha, ela NAO deve ir para o codigo
 * publicado.                                                                */
#define WIFI_AP_SSID   "Cat Mood"
