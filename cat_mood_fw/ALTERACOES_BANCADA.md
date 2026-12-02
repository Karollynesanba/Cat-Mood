# Alterações feitas a partir do firmware do repositório Cat-Mood (cat_mood_fw)

Base: https://github.com/Karollynesanba/Cat-Mood (pasta cat_mood_fw), commit 3902151.
Só mudei `include/config_provisoria.h`, `src/cat_mood_sensor.cpp` e um comentário em `include/cat_mood_sensor.h`.
Wi-Fi, painel, `/dados`, rostos do LCD e lógica de nível ficaram como estavam.

## Pinos (testados na bancada, tela e sensor funcionando)
| Item | Antes (provisório) | Agora |
|---|---|---|
| TFT DC | 27 | 16 (RX2) |
| TFT RST | 4 | 17 (TX2) |
| TFT BL/LED | 32 | 21 |
| TFT CS / SCK / MOSI | 5 / 18 / 23 | iguais |
| Sensor AOUT | 34 | igual |
| Sensor VCC | não previsto | GPIO27 (alimentado pelo pino; o único 3V3 fica para a tela) |

## Sensor e calibração
- Leitura em **milivolts** (`analogReadMilliVolts`) em vez de `analogRead` bruto.
- `RAW_SECO = 1780` mV (terra seca) e `RAW_UMIDO = 535` mV (terra molhada/saturada). Provisórios: refazer se a terra, o vaso ou a posição do sensor mudarem.
- Falha de leitura: fora de 250–3000 mV (fio AOUT solto lê ~170 mV).
- Com 30/70: sede quando a leitura passa de ~1405 mV; encharcado abaixo de ~908 mV.

## Não verificado
- **Não compilei no PlatformIO** (sem acesso de rede aqui). Só testei a lógica de nível no PC.
- O painel mostra "Leitura bruta (ADC)", mas agora o valor é em mV (texto da página não alterado).
- Wi-Fi + painel com dados reais e os rostos na tela real: não testados.

## Rosto "sede" novo (olhar pidão com lágrimas) — 01/12

- `src/cat_mood_display.cpp`: o caso `CM_SEDE` agora chama `desenhar_sede()`:
  olhos bem grandes (raio ~45 px) com pupila larga, dois brilhos que tremem de leve, água azul-clara
  na parte de baixo do olho, sobrancelhas tristes e boca pequena virada para baixo.
  Uma lágrima se forma embaixo de cada olho, cai e some (olho direito atrasado
  1,5 s em relação ao esquerdo).
- `include/cat_mood_display.h`: nova função `cat_mood_display_animar()`.
- `src/main.cpp`: `loop()` chama `cat_mood_display_animar()` a cada volta
  (só faz algo no estado "sede", ~16 quadros/s, redesenha pedaços pequenos).
- Os outros rostos (feliz, encharcado, erro) não mudaram.
- Ajustes rápidos no topo do bloco "sede" do `.cpp`: `ANIM_FRAME_MS` (velocidade),
  `LAGRIMA_PERIODO` (tempo de cada gota), `LAGRIMA_DEFASA`.
- Conferido só num simulador no computador (biblioteca Adafruit GFX real, tela
  virtual 320x240). NÃO foi testado na placa: o ritmo real da animação no
  ILI9341 pode ser um pouco mais lento que o da prévia.

## Rosto "feliz" novo — 01/12

- `src/cat_mood_display.cpp`: o caso `CM_FELIZ` agora chama `desenhar_feliz()`:
  olhos sorridentes (arcos ^ ^), bochechas rosa, focinho, boca aberta com língua e
  três bigodes de cada lado. É estático (desenhado uma vez, sem animação).
- Conferido só no simulador no computador; NÃO testado na placa.
- Os rostos "encharcado" e "erro" não mudaram.

## Focinho em todas as carinhas, sem bigodes — 01/12

- `src/cat_mood_display.cpp`: nova função `focinho()` (triângulo rosa de ponta para
  baixo) usada nos 4 rostos (sede, feliz, encharcado, erro). Os bigodes do rosto
  feliz foram removidos.
- Conferido só no simulador no computador; NÃO testado na placa.

## Rosto "encharcado" novo e X do erro mais grosso — 01/12

- `desenhar_encharcado()`: olhos espremidos > <, boquinha ondulada, focinho e gotas
  de água em volta (substitui os olhos redondos com gotas). Estático.
- `olho_x()` (rosto de erro): traço do X agora com ~9 px (antes ~3 px); a boca do
  erro passou de 6 para 8 px de altura.
- Conferido só no simulador no computador; NÃO testado na placa.

## Todas as carinhas animadas — 01/12

`cat_mood_display_animar()` (chamada em todo `loop()`, ~16 quadros/s) agora anima os 4 rostos:

- **sede:** brilho dos olhos tremendo e lágrimas que se formam e caem (como antes).
- **feliz:** a boca abre e fecha devagar (sorrindo, ciclo de 2,6 s) e as bochechas pulsam
  junto. Ajuste: `FELIZ_PERIODO`.
- **encharcado:** 6 gotas de chuva caem pelos lados do rosto, sem passar por cima
  dos olhos, do focinho nem da boca. Ajuste: vetores `xs`, `rs`, `per`, `def` em
  `desenhar_encharcado()` (posição, tamanho, tempo e atraso de cada gota).
- **erro:** o X e a boca pulsam entre vermelho escuro e vivo (ciclo de 1,4 s).
  Ajuste: `ERRO_PERIODO`.

Conferido só no simulador no computador (biblioteca Adafruit GFX real): em 160
quadros a chuva não altera nenhum pixel do rosto, a forma do erro não muda (só a
cor) e o feliz só mexe na boca e nas bochechas. NÃO testado na placa: o ritmo real
no ILI9341 pode ser mais lento que o da prévia.

## Rosto mais embaixo — 01/12

- `include/config_provisoria.h`: novo `ROSTO_DESLOC_Y` (30 px). Desce o rosto em todas
  as carinhas; as lágrimas, a chuva e os olhos acompanham. Aumentar desce mais,
  0 volta à posição anterior. Conferido só no simulador; NÃO testado na placa.

## Modo teste dos rostos — 01/12

- `include/config_provisoria.h`: `TESTE_ROSTOS` (0 = normal, 1 = teste) e `TESTE_ROSTOS_MS` (8000).
  Com 1, o LCD passa sozinho por sede → feliz → encharcado → erro, trocando a cada
  8 s, e o botão BOOT avança para a próxima na hora. O Serial mostra "TESTE de rosto: ...".
  O painel Wi-Fi continua com a leitura real do sensor. Depois do teste, voltar para 0 e gravar de novo.
- `src/main.cpp`: função `testeRostos()` (só compilada quando `TESTE_ROSTOS` é 1).
- Conferido no computador: o código compila com o teste ligado e desligado (com bibliotecas
  de mentirinha para o Wi-Fi) e, em 6 trocas de rosto seguidas, a tela fica idêntica a um
  início limpo (sem resto do rosto anterior). NÃO testado na placa.

## Nova calibração (01/12) — sensor refeito, escala por 4 pontos

Medidas (sensor ligado direto, depois de corrigir o mau contato):
- ar, seco: ~2022 mV (estável)
- terra completamente seca: ~1912 mV
- terra drenada 2 dias depois da rega: ~950 mV  → deve ser "ok"
- terra logo depois de regar até escorrer: ~780 mV → deve ser "ok"

Mudanças:
- `include/config_provisoria.h`: `RAW_SECO 1912`, novos `RAW_LIM_SEDE 1500` e
  `RAW_LIM_ENCHARCADO 600`, `RAW_UMIDO 535` (este ainda da calibração antiga).
- `src/nivel_umidade.cpp/.h`: nova `calcular_nivel_4pontos()`: 0% em RAW_SECO,
  30% em RAW_LIM_SEDE, 70% em RAW_LIM_ENCHARCADO, 100% em RAW_UMIDO (retas entre
  os pontos). Os limites de estado do painel (30 e 70) não mudaram.
- `src/cat_mood_sensor.cpp`: usa a nova função.
- `tools_pc/test_nivel.cpp`: 15 testes novos (42 casos, 0 falhas no PC).

Resultado em mV: sede de ~1478 mV para cima; feliz de ~601 a ~1477 mV;
encharcado de 600 mV para baixo; erro abaixo de 250 ou acima de 3000 mV.
Os valores 1500 e 600 são ESCOLHA PROVISÓRIA (precisam da confirmação do grupo);
o ponto úmido de 535 mV só afeta a porcentagem acima de 70%, não o estado.
