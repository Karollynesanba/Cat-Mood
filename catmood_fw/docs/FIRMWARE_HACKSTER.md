# CatMood — Firmware da ESP32

> **Rascunho para a seção "firmware" do projeto no Hackster.io.**
> Campos marcados **[PREENCHER]** só podem ser preenchidos depois de testar na placa. **Não afirme nenhum teste que não foi feito.**

## Identificação do projeto
O nome do projeto na Story é **CatMood**. O painel web se chama **CatPop**, o repositório continua em [Karollynesanba/CatPop](https://github.com/Karollynesanba/CatPop) e a rede Wi-Fi criada pela ESP32 se chama **MoodCat**.

Na seção Como funciona, use a frase: **No painel web do CatMood, aberto no celular, é possível acompanhar o índice de umidade e o estado da planta.**

## O que o firmware faz
1. Lê o sensor de umidade do solo (analógico) 16 vezes e tira a média, uma vez por segundo.
2. Converte a leitura em um **índice de umidade de 0 a 100, relativo à calibração** (não é porcentagem real de água).
3. Classifica o estado da planta: **sede**, **feliz**, **encharcado** ou **erro**.
4. Mostra no LCD a expressão do gatinho correspondente ao estado.
5. Entrega os dados em JSON, em `/dados`, pela rede Wi-Fi própria da ESP32, para o painel **CatPop** (a página e o servidor web vêm do sketch `moodcat_web.ino` da Integrante 4; o `main.cpp` junta as duas partes).

## Hardware
| Peça | Modelo |
|---|---|
| Placa | ESP32 com módulo ESP32-WROOM-32 (anúncio: DevKit V1, 30 pinos; eletrônica: "DevKitC") **[CONFIRMAR o modelo exato na placa física]** |
| Sensor | Sensor de umidade do solo V1.2, saída analógica (plano: capacitivo; eletrônica: "SparkFun V1.2, pino SIG") **[CONFIRMAR o modelo e o nome do pino no sensor físico]** |
| Display | LCD TFT 2,8", 240 × 320, controlador ILI9341, SPI, sem touch (conforme anúncio) **[CONFIRMAR no módulo físico]** |

## Ligações
Os GPIOs abaixo são a **proposta da Integrante 2** (esquema eletrônico), usada em `include/config_provisoria.h`. **[CONFIRMAR na montagem física]**

| Sinal | GPIO | Observação |
|---|---|---|
| Sensor (saída analógica) | 34 | Pino ADC1. O ADC2 não funciona com Wi-Fi ligado. Alimentação em 3,3 V |
| Display SCK | 18 | Fixo pelo SPI padrão da ESP32 |
| Display SDA/MOSI | 23 | Fixo pelo SPI padrão da ESP32 |
| Display CS | 5 | Se o módulo não tiver CS, usar -1 |
| Display DC | 27 | |
| Display RST | 4 | |
| Display BL / LED (backlight) | 32 | -1 se ligado direto no 3V3 |

## Estados
O índice vai de 0 (leitura igual ao ponto "seco" calibrado) a 100 (ponto "úmido" calibrado).

| Estado | Condição | Rosto |
|---|---|---|
| sede | índice ≤ 30 | olhos cansados, boca triste, gota |
| feliz | entre 31 e 69 | olhos abertos, sorriso |
| encharcado | índice ≥ 70 | olhos grandes, boca em "O", gotas |
| erro | sem calibração ou leitura inválida (0 ou 4095) | olhos em X |

Os limites 30 e 70 estão em `LIMITE_SEDE` e `LIMITE_ENCHARCADO` e podem ser ajustados.

## Calibração
1. Com o sensor **seco** (no ar ou solo seco), anote a `leitura` mostrada no monitor serial → `RAW_SECO`.
2. Com o sensor no **solo úmido** (até a linha indicada no sensor), anote a `leitura` → `RAW_UMIDO`.
3. Escreva os dois valores em `include/config_provisoria.h`, compile e grave de novo.

| Condição | Leitura bruta (média de 16) |
|---|---|
| Seco (`RAW_SECO`) | **[PREENCHER]** |
| Úmido (`RAW_UMIDO`) | **[PREENCHER]** |

Enquanto os dois valores forem iguais, o firmware informa "Sensor sem calibração." e o estado `erro`.

## Formato dos dados (`GET /dados`)
```json
{"umidade":50,"leitura":2100,"estado":"feliz","mensagem":"Solo no ponto certo.","nuvem":"desligada","uptime":123}
```
(Os números são só um exemplo do formato, não são medições.)

| Campo | Significado |
|---|---|
| `umidade` | Índice 0–100 relativo à calibração; `null` no estado `erro` |
| `leitura` | Valor bruto do ADC (média) |
| `estado` | `sede`, `feliz`, `encharcado` ou `erro` |
| `mensagem` | Texto do estado ("Preciso de água! Encha o reservatório.", "Solo no ponto certo.", "Água demais! Espere secar."); no `erro`, o motivo ("Sensor sem calibração." ou "Leitura fora da faixa. Verifique o sensor.") |
| `nuvem` | Status do envio ao ThingSpeak, mostrado como recebido |
| `uptime` | Segundos desde que a placa ligou |

## Como compilar e gravar
1. Instalar o VS Code e a extensão **PlatformIO**.
2. Abrir a pasta do projeto (a que contém `platformio.ini`).
3. Clicar em **Build** (✓); na primeira vez, as bibliotecas e o suporte à ESP32 são baixados.
4. Conectar a ESP32 por USB e clicar em **Upload** (→).
5. Abrir o **Monitor Serial** a 115200 para ver as leituras.
6. Conectar o celular à rede **MoodCat** e abrir `http://192.168.4.1`.

**Rede e segredos:** a rede **MoodCat** é aberta (sem senha), como no sketch da Integrante 4. O ThingSpeak **ainda não está implementado** (`nuvem` fica `desligada`). Se for incluído, a chave **não deve aparecer no código publicado**: usar um arquivo separado (`segredos.h`) e publicar só um `segredos_exemplo.h` com valores de mentira.

## Organização do código
| Arquivo | Função |
|---|---|
| `src/nivel_umidade.cpp` | Conta do índice e classificação do estado |
| `src/catmood_sensor.cpp` | Leitura do ADC, validação da calibração e do valor lido |
| `src/catmood_display.cpp` | Expressões do gatinho no LCD |
| `src/main.cpp` | Programa principal: Wi-Fi, servidor (`/` e `/dados`, da Integrante 4), sensor e LCD |
| `include/pagina_catpop.h` | Página do painel CatPop embutida na flash (cópia do `index.html` da Integrante 4) |
| `include/config_provisoria.h` | Pinos, calibração, limites e textos |

## Testes
**Feitos no computador (sem a placa):**
- Lógica do índice, dos estados e da validação de calibração: 27 casos de teste, todos aprovados.
- Programa principal rodado no PC com sensor e Wi-Fi simulados: `/dados` devolve JSON correto para feliz, encharcado, sem calibração e leitura fora da faixa; `/` entrega a página; rota inexistente dá 404.
- A página embutida é idêntica ao `index.html` da Integrante 4 (conferido byte a byte).
- Rostos desenhados em um quadro virtual de 320 × 240 e conferidos visualmente.

**Na placa — [PREENCHER após testar; deixe desmarcado o que não foi feito]:**
- [ ] O projeto compila no PlatformIO
- [ ] A ESP32 grava e o monitor serial mostra as leituras
- [ ] A leitura muda entre sensor seco e úmido
- [ ] Calibração registrada na tabela acima
- [ ] O LCD mostra os quatro rostos e muda com o estado
- [ ] O celular recebe `/dados` e o estado acompanha o LCD

## Limitações
- O índice é **relativo à calibração**, não é porcentagem real de água, e precisa ser recalibrado se o solo ou a posição do sensor mudarem.
- O ADC da ESP32 tem ruído; por isso o firmware usa a média de 16 leituras.
- A piscada e outras animações **não foram implementadas**.
- O rosto só é redesenhado quando o estado muda.
- Posições e cores dos rostos são exemplos e precisam de ajuste na tela real.
- **[PREENCHER]** outras limitações observadas nos testes.
