# Cat Mood - firmware integrado

Atualizado em 01/12/2026 com os ajustes recebidos de bancada. O firmware usa C++/Arduino e PlatformIO, integra sensor, LCD e painel web local.

## Acesso e dados

Conecte o celular à rede aberta **Cat Mood** e abra http://192.168.4.1. Confira o IP no monitor serial a 115200 baud.
O painel consulta GET /dados a cada segundo e mostra o gato branco.

| Campo | Formato |
|---|---|
| umidade | Índice inteiro de 0 a 100, relativo à calibração; null no erro |
| leitura | Média de 16 leituras em milivolts (mV) |
| estado | sede, feliz, encharcado ou erro |
| mensagem | Orientação do estado ou motivo do erro |
| nuvem | Texto informativo; nesta versão, desligada |
| uptime | Segundos desde a inicialização |

O painel identifica a leitura como **Leitura do sensor (mV)**. O contrato JSON mantém os mesmos campos.

## Pinos recebidos da bancada

| Sinal | GPIO |
|---|---|
| Sensor AOUT | 34 |
| Sensor VCC | 27 |
| Display CS / SCK / MOSI | 5 / 18 / 23 |
| Display DC / RST / BL | 16 / 17 / 21 |

A alimentação do sensor pelo GPIO27 e o funcionamento básico do ILI9341 foram relatados no material enviado. A inicialização aguarda 500 ms para estabilizar o sensor.
O display selecionado é ILI9341, rotação 1. O ST7789 permanece disponível em DISPLAY_TIPO.
Os pinos e a alimentação devem corresponder à montagem física usada pelo grupo.

## Calibração por quatro pontos

A leitura usa analogReadMilliVolts() com atenuação de 11 dB. Os pontos ficam em include/config_provisoria.h.

| Parâmetro | Leitura (mV) | Índice |
|---|---:|---:|
| RAW_SECO | 1912 | 0 |
| RAW_LIM_SEDE | 1500 | 30 |
| RAW_LIM_ENCHARCADO | 600 | 70 |
| RAW_UMIDO | 535 | 100 |

A função calcular_nivel_4pontos() interpola retas entre os pontos e limita o resultado a 0..100.
Os pontos precisam obedecer à ordem seco > limite sede > limite encharcado > úmido. Pontos fora dessa ordem geram erro.
Os limites de 1500 e 600 mV são escolhas provisórias do grupo. O ponto de 535 mV vem da calibração anterior e precisa de nova medição.

Os estados usam o índice inteiro: **sede <= 30**, **feliz > 30 e < 70**, **encharcado >= 70**.
A divisão inteira produz sede a partir de aproximadamente 1478 mV, feliz de 601 a 1477 mV e encharcado até 600 mV.
As leituras de 950 mV e 780 mV resultam em índices 54 e 62, ambos felizes.
A faixa válida de leitura é **250 a 3000 mV, inclusive**. Fora dela, o firmware envia umidade: null, estado: "erro" e a mensagem correspondente.

## Display e modo de teste

Os quatro rostos têm animações. Sede usa olhos grandes e lágrimas; feliz movimenta a boca e as bochechas; encharcado mostra chuva nas laterais; erro pulsa a cor dos olhos em X e da boca.
O rosto é deslocado 30 pixels para baixo por ROSTO_DESLOC_Y.
cat_mood_display_animar() é chamada em cada volta do loop, com atualização nominal a cada 60 ms.

TESTE_ROSTOS está em **0**, para funcionamento normal. Com **1**, o LCD percorre os quatro estados a cada 8 segundos e o botão BOOT avança o rosto. O painel continua exibindo a leitura real.
Depois de testar, volte para 0 e grave novamente.

## Como compilar e gravar

1. Abra esta pasta no VS Code com PlatformIO.
2. Confira placa, pinagem, DISPLAY_TIPO e calibração.
3. Execute Build, depois Upload com a ESP32 conectada por USB.
4. Abra o monitor serial a 115200 baud e conecte o celular à rede Cat Mood.

O perfil é esp32dev, framework Arduino. As bibliotecas Adafruit estão em platformio.ini.
A pasta .pio e os arquivos gerados pelo ambiente de desenvolvimento ficam fora do versionamento.

## Verificações e pendências

- **Confirmado nesta atualização:** 42 casos de teste da lógica C++ executados no computador, sem falhas.
- **Relatado no material enviado:** funcionamento básico de tela/sensor e medições em bancada; animações conferidas em simulador.
- **Pendente:** build completo desta versão no PlatformIO e validação integrada na ESP32, incluindo Wi-Fi, painel e animações.
- ThingSpeak permanece desativado.
- O responsável pela entrega final e publicação no Hackster deve ser definido pelo grupo.

Consulte [ALTERACOES_BANCADA.md](ALTERACOES_BANCADA.md) para o histórico recebido e [docs/FIRMWARE_HACKSTER.md](docs/FIRMWARE_HACKSTER.md) para o texto técnico.