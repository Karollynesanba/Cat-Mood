# Cat Mood - firmware da ESP32

Versão documentada em 01/12/2026. Texto técnico para a seção de firmware no Hackster.

## Funcionamento

O Cat Mood é um vaso com rega por capilaridade. A ESP32 lê o sensor e converte a tensão em um índice relativo à calibração. O LCD mostra o rosto do gato e o celular acompanha as leituras no painel web.

O firmware em C++ usa Arduino/PlatformIO e cria a rede aberta Cat Mood. Ao conectar o celular e abrir http://192.168.4.1, o painel consulta GET /dados a cada segundo.
A integração ThingSpeak ainda está desativada.

## Hardware e pinagem

A configuração atual seleciona ESP32 genérica (esp32dev) e LCD ILI9341 2,8", 240 x 320, com rotação 1. O modelo exato da placa deve ser conferido fisicamente.
O material de bancada informa funcionamento básico do display e do sensor com esta ligação:

| Sinal | GPIO |
|---|---|
| Sensor AOUT | 34 |
| Sensor VCC | 27 |
| Display CS | 5 |
| Display SCK | 18 |
| Display MOSI | 23 |
| Display DC | 16 |
| Display RST | 17 |
| Display BL / LED | 21 |

O firmware liga o GPIO27 e aguarda 500 ms antes das leituras. A configuração deve corresponder à montagem utilizada pelo grupo.

## Leitura e calibração

A cada segundo, o programa calcula a média de 16 leituras com analogReadMilliVolts(), usando atenuação de 11 dB. O campo leitura agora está em mV.

A escala relativa usa interpolação linear entre quatro pontos:

| Ponto | Leitura (mV) | Índice |
|---|---:|---:|
| Seco | 1912 | 0 |
| Limite de sede | 1500 | 30 |
| Limite de encharcado | 600 | 70 |
| Úmido | 535 | 100 |

Os pontos de 1500 e 600 mV são escolhas provisórias do grupo. O valor de 535 mV vem de calibração anterior e requer nova medição. Recalibre se mudar o solo, o vaso ou a posição do sensor.

| Estado | Regra do índice |
|---|---|
| sede | <= 30 |
| feliz | > 30 e < 70 |
| encharcado | >= 70 |
| erro | Leitura fora da faixa válida ou calibração inválida |

A faixa válida vai de 250 a 3000 mV, inclusive. Pela divisão inteira, o início efetivo da faixa feliz ocorre em 1477 mV; 1478 mV ainda resulta em sede.
As medições de 950 mV e 780 mV resultam nos índices 54 e 62, ambos felizes.
O índice expressa uma escala relativa à calibração, sem representar o percentual real de água no solo.

## Painel e JSON

O painel tem gato branco e identifica a medida como Leitura do sensor (mV).
Exemplo de formato, sem representar uma medição atual:

{"umidade":54,"leitura":950,"estado":"feliz","mensagem":"Solo no ponto certo.","nuvem":"desligada","uptime":123}

Quando houver erro, umidade é null, estado é erro e mensagem informa o motivo.
O painel mostra um traço no índice, exibe a mensagem e deixa uma lacuna no histórico.

## Animações no LCD

- Sede: olhos grandes com brilho e lágrimas.
- Feliz: boca e bochechas animadas.
- Encharcado: gotas nas laterais do rosto.
- Erro: pulsação da cor dos olhos em X e da boca.

O rosto está deslocado 30 pixels para baixo. A animação usa atualização nominal de 60 ms.
TESTE_ROSTOS está em 0. Para testar os rostos no LCD, use 1: a tela alterna os estados a cada 8 segundos e o botão BOOT avança a sequência. O painel continua lendo o sensor real.

## Compilar e gravar

1. Abra cat_mood_fw no VS Code com PlatformIO.
2. Confira as configurações em include/config_provisoria.h.
3. Execute Build e depois Upload com a placa conectada.
4. Confira o monitor serial a 115200 baud e o painel pelo celular.

## Evidências e testes pendentes

Nesta integração, os 42 testes de lógica do C++ foram executados no computador e passaram.
O material recebido relata medições e funcionamento básico de sensor/display na bancada, além de verificações das animações em simulador.

O build completo da versão atual e sua validação integrada na ESP32 ainda precisam ser registrados:

- [ ] Build completo no PlatformIO.
- [ ] Gravação da versão atual na placa.
- [ ] Conferência dos quatro pontos de calibração no vaso.
- [ ] Conferência das animações no LCD físico.
- [ ] Painel e LCD acompanhando os dados reais pela rede Wi-Fi.

O histórico detalhado recebido está em [ALTERACOES_BANCADA.md](../ALTERACOES_BANCADA.md).