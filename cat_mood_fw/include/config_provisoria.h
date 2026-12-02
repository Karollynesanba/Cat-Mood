#pragma once
/*
 * ============================================================================
 *  CONFIGURACAO DE BANCADA - AJUSTES RECEBIDOS EM 01/12/2026
 *  Cada item marcado "CONFIRMAR" precisa ser validado antes de ligar a placa.
 * ============================================================================
 */

/* ---- Pinos (CONFIRMAR COM A INTEGRANTE 2; so a pinagem real vale) ---------
 * Escolhi GPIOs "seguros" so para ter um valor de partida: evitei os pinos
 * 6-11 (flash) e 0, 2, 12, 15 (pinos de boot).                              */
#define PIN_SENSOR_UMIDADE   34  /* TESTADO NA BANCADA (AOUT). 34 e um pino ADC1 (so entrada).
                                    O ADC2 nao funciona com Wi-Fi ligado.    */

/* O sensor e alimentado por um pino da ESP32 (VCC do sensor -> GPIO27), porque
 * o unico 3V3 da placa ja esta ocupado pela tela. TESTADO NA BANCADA.        */
#define PIN_SENSOR_VCC       27
#define SENSOR_ESTABILIZA_MS 500  /* espera apos ligar o sensor antes de ler  */

/* Display (ST7789 ou ILI9341; usado por cat_mood_display.cpp).
 * SCK e MOSI NAO sao escolhidos no codigo: o SPI "padrao" da ESP32 usa
 * GPIO18 (SCK) e GPIO23 (MOSI). A Integrante 2 precisa ter ligado ai.        */
#define PIN_TFT_SCK          18  /* TESTADO NA BANCADA: fixo pelo SPI padrao */
#define PIN_TFT_MOSI         23  /* TESTADO NA BANCADA: fixo pelo SPI padrao (SDI/SDA do modulo) */
#define PIN_TFT_CS            5  /* TESTADO NA BANCADA */
#define PIN_TFT_DC           16  /* TESTADO NA BANCADA (RX2): DC da tela */
#define PIN_TFT_RST          17  /* TESTADO NA BANCADA (TX2): RESET da tela */
#define PIN_TFT_BL           21  /* TESTADO NA BANCADA: LED (backlight) da tela, nivel alto liga.
                                    Nao usar o GPIO19: e o MISO do SPI padrao.  */

/* QUAL DISPLAY ESTA MONTADO? (CONFIRMAR com a Integrante 2, olhando o modulo)
 *   1 = ST7789 1.69" 240x280 (display do plano original)
 *   2 = ILI9341 2.8"  240x320 (anuncio informado depois; sem touch)
 * Padrao 2 so porque foi o ultimo informado. Trocar o numero e recompilar.
 * Dados dos dois vem da descricao dos vendedores (nao conferidos no modulo).
 * ILI9341: LED = backlight (PIN_TFT_BL); SDO/MISO nao e usado; pinos T_*
 * (touch) ficam sem ligacao.                                                */
#define DISPLAY_TIPO          2  /* TESTADO NA BANCADA: ILI9341 2.8" funcionando */

#if DISPLAY_TIPO == 1
#define DISPLAY_LARGURA     240
#define DISPLAY_ALTURA      280
#else
#define DISPLAY_LARGURA     240
#define DISPLAY_ALTURA      320
#endif

#define DISPLAY_ROTACAO       1  /* CONFIRMAR/TESTAR: 1 ou 3 = horizontal; troque
                                    se o rosto aparecer de cabeca para baixo  */

/* Quanto descer o rosto na tela, em pixels (todas as carinhas). A moldura do gato
 * cobre um pouco o topo, entao o rosto fica mais bem centrado um pouco mais baixo.
 * Aumente para descer mais, diminua (ou 0) para subir. Teste: 0 a ~40.        */
#define ROSTO_DESLOC_Y       30

/* MODO TESTE DOS ROSTOS: 1 = ignora o sensor no LCD e passa pelas 4 carinhas
 * (sede, feliz, encharcado, erro) sozinha, trocando a cada TESTE_ROSTOS_MS.
 * O botao BOOT da placa avanca para a proxima na hora. O painel Wi-Fi continua
 * mostrando a leitura real. Depois de testar, volte para 0 e grave de novo.   */
#define TESTE_ROSTOS          0
#define TESTE_ROSTOS_MS    8000

/* ---- Calibracao (valores em MILIVOLTS, medidos na bancada em 01/12) -------
 * A leitura usa analogReadMilliVolts() (corrige a curva do ADC da ESP32).
 * O sensor DESCE a tensao quando a terra molha. Pontos da escala 0..100:
 *   RAW_SECO           0%   terra completamente seca (medido: ~1912 mV)
 *   RAW_LIM_SEDE      30%   daqui para cima (mais seco) o gato fica com SEDE
 *   RAW_LIM_ENCHARCADO 70%  daqui para baixo (mais molhado) fica ENCHARCADO
 *   RAW_UMIDO        100%   terra encharcada (PROVISORIO: 535 mV, da calibracao
 *                           antiga; refazer regando ate saturar)
 * Entre RAW_LIM_SEDE e RAW_LIM_ENCHARCADO o gato fica FELIZ ("ok"). Medidos:
 * ~950 mV (terra drenada 2 dias depois da rega) e ~780 mV (logo apos regar ate
 * escorrer) = os dois "ok". Os dois limites sao ESCOLHA (ajustavel) e os valores
 * 1500 e 600 sao PROVISORIOS: confirmar com o grupo.
 * Os limites 30 e 70 abaixo (LIMITE_*) continuam os do painel da Integrante 4. */
#define RAW_SECO           1912  /* mV com a terra seca    */
#define RAW_LIM_SEDE       1500  /* mV: acima disto = sede (PROVISORIO) */
#define RAW_LIM_ENCHARCADO  600  /* mV: abaixo disto = encharcado (PROVISORIO) */
#define RAW_UMIDO           535  /* mV com a terra molhada (PROVISORIO) */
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

/* "Falha de leitura": em mV. Com o fio AOUT solto, a entrada flutuante leu
 * ~170 mV na bancada (abaixo de MV_MIN_OK); saturado ~3100 mV (acima de MV_MAX_OK).
 * Faixa util medida: ~535 a ~2010 mV. TESTAR de novo se mudar o sensor.      */
#define MV_MIN_OK           250
#define MV_MAX_OK          3000

/* ---- Wi-Fi (conforme o sketch da Integrante 4) --------------------------------
 * A ESP32 cria a rede ABERTA "Cat Mood" ("conforme combinado", segundo o
 * sketch). O celular conecta nela e abre http://192.168.4.1 (CONFERIR o IP
 * na serial). Se o grupo decidir usar senha, ela NAO deve ir para o codigo
 * publicado.                                                                */
#define WIFI_AP_SSID   "Cat Mood"
