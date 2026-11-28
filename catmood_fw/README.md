# CatMood — firmware integrado

**Estado: rascunho NÃO testado na placa.** Tudo que depende de hardware, equipe ou professor está marcado `CONFIRMAR` / `MEDIR` / `TESTAR` em `include/config_provisoria.h`.
O professor liberou **C++** (informado pelo grupo); **Assembly não é mais necessário**. A versão em Assembly ficou arquivada em outro projeto (`catmood_asm`), fora deste.

## Nomes usados no projeto

- **CatMood** é o nome do projeto e deve ser usado na Story do Hackster.
- **CatPop** é o nome do painel web e do repositório.
- **MoodCat** é o nome da rede Wi-Fi aberta criada pela ESP32.
- **catmood_fw** é a pasta do firmware integrado em C++.

## Pendências
| Item | Quem confirma |
|---|---|
| As bibliotecas (Wi-Fi/WebServer do Arduino, Adafruit do display) são permitidas? | Professor |
| GPIO do sensor, GPIOs do display (CS, DC, RST, BL), SCK/MOSI nos pinos 18/23, placa real | Integrante 2 |
| Orientação do display na caixa (rotação 1 ou 3) | Integrante 1/2 |
| Testar o painel integrado na ESP32 e decidir sobre ThingSpeak | Integrante 4 / grupo |
| Valores de seco/úmido (`RAW_SECO`, `RAW_UMIDO`) | Medir com a placa |

## Arquivos
- `include/nivel_umidade.h` + `src/nivel_umidade.cpp` — conta do nível (0–100 relativo à calibração) e classificação (sede / feliz / encharcado / erro). C++ puro, **testado no PC**.
- `include/catmood_sensor.h` + `src/catmood_sensor.cpp` — lê o ADC (média de 16 amostras), valida, usa a lógica acima e valida a calibração. Sem Wi-Fi.
- `include/catmood_display.h` + `src/catmood_display.cpp` — 4 rostos no display ILI9341 2,8" 240×320 (biblioteca Adafruit); também suporta o ST7789 1,69" pela chave `DISPLAY_TIPO`. Só redesenha quando o estado muda. Sem piscada/animação ainda.
- `src/main.cpp` — **firmware junto**: Wi-Fi aberta MoodCat, rotas `/` e `/dados` (código do `moodcat_web.ino` da Integrante 4) + leitura do sensor + rosto no LCD a cada leitura.
- `include/pagina_catpop.h` — painel CatPop embutido (cópia sem alteração do `index.html` dela).
- `include/config_provisoria.h` — pinos, calibração, limites, textos.
- `tools_pc/test_nivel.cpp` — teste no PC da lógica (não vai para a placa).

## Contrato com a Integrante 4 (informado por ela)
- Rede **MoodCat** (aberta, como no sketch dela); painel **CatPop** em `http://192.168.4.1`.
- O painel consulta **`GET /dados` a cada 1 s**:
```json
{"umidade":50,"leitura":2100,"estado":"feliz","mensagem":"Solo no ponto certo.","nuvem":"desligada","uptime":123}
```
- `estado`: `"sede"`, `"feliz"` ou `"encharcado"` (sede em <= 30, feliz em > 30 e < 70, encharcado em >= 70). `mensagem` traz os textos do sketch dela ("Preciso de água! Encha o reservatório." / "Solo no ponto certo." / "Água demais! Espere secar."). No `erro`: "Sensor sem calibração." ou "Leitura fora da faixa. Verifique o sensor." (iguais aos do sketch dela).
- `umidade`: **Índice de umidade do solo**, escala relativa 0–100 baseada na calibração (não é % real). `null` no erro — o `index.html` atual dela já trata `null` (mostra "—" e a mensagem).
- `nuvem`: texto mostrado como recebido (`desligada`, `sem internet`, `enviado`, `erro <código>`).
- Os números do exemplo são só o formato, não são medições.

## Junção (feita em 27/11)
O `main.cpp` usa o código do `moodcat_web.ino` (rotas, `textoJson`, página) e troca a leitura de umidade por `catmood_ler()`; chama `catmood_display_mostrar()` a cada leitura. **ThingSpeak não está implementado** (`nuvem` = `desligada`). Se o `index.html` dela mudar, atualizar `include/pagina_catpop.h`.

## Como compilar e gravar (quando houver placa)
1. VS Code + PlatformIO; abrir esta pasta (a que tem o `platformio.ini`).
2. *Build* (✓). Na primeira vez baixa as ferramentas e as bibliotecas do display. Depois fixar as versões em `lib_deps`.
3. *Upload* (→) com a ESP32 no USB; *Monitor* (tomada) a 115200.

## Calibração (com a placa)
1. Sensor seco → anotar `leitura` → `RAW_SECO`.
2. Sensor no úmido → anotar `leitura` → `RAW_UMIDO`.
3. Ajustar `LIMITE_SEDE` e `LIMITE_ENCHARCADO`.
Enquanto `RAW_SECO == RAW_UMIDO`, o firmware informa erro/"sem calibração".

## Display: o que ajustar olhando a tela
Posições, tamanhos e cores dos rostos são exemplos proporcionais ao tamanho da tela. Se o rosto aparecer de cabeça para baixo, trocar `DISPLAY_ROTACAO` (1 ↔ 3). Se a imagem falhar com fios longos, reduzir a velocidade do SPI. Se a biblioteca não servir, alternativas: TFT_eSPI ou LovyanGFX.

## Verificado × não verificado
- **Feito no PC:** a lógica passou em 27 casos de teste; o `main.cpp` rodou no PC com sensor/Wi-Fi simulados e o `/dados` saiu certo em todos os estados; a página embutida é idêntica ao `index.html` dela; os 4 rostos foram desenhados num quadro virtual de 320×240 (ILI9341) e conferidos visualmente; os arquivos passam na checagem de sintaxe do compilador da ESP32 (com cabeçalhos de mentira). A API das bibliotecas do display (ILI9341: `Adafruit_ILI9341(cs, dc, rst)` e `begin()`; ST7789: `init(240, 280)`) foi conferida no código-fonte dela.
- **NÃO feito:** Build real no PlatformIO, gravação, leitura do sensor, tela real, Wi-Fi, painel CatPop, ThingSpeak.
