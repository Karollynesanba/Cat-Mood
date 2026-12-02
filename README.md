# Cat Mood

Vaso com rega por capilaridade, sensor de umidade e um gato que representa o estado da planta.

## Nome do projeto

**Cat Mood** é o nome do projeto, do painel web e da rede Wi-Fi.
O repositório usa **Cat-Mood** e os nomes técnicos usam **cat_mood**.

## Arquivos e documentação

- [Firmware integrado](cat_mood_fw/) com sensor, LCD, painel e servidor web.
- [Instruções de configuração e gravação](cat_mood_fw/README.md).
- [Texto técnico para o Hackster](cat_mood_fw/docs/FIRMWARE_HACKSTER.md).
- [Documentação em PDF](cat_mood_fw/docs/Cat-Mood-documentacao-atualizada.pdf).
- [Painel web](index.html).
- [Sketch base do painel](cat_mood_web/cat_mood_web.ino), versão anterior à leitura em mV, mantida como referência histórica. Para a versão atual, use cat_mood_fw.

## Funcionamento

Conecte o celular à rede Cat Mood da ESP32 e abra http://192.168.4.1.
O painel consulta GET /dados a cada segundo. O índice vai de 0 a 100 e depende da calibração.

- sede em índice <= 30.
- feliz em índice > 30 e < 70.
- encharcado em índice >= 70.
- erro quando faltar calibração ou houver leitura inválida. O JSON envia umidade como null.

O [site no GitHub Pages](https://karollynesanba.github.io/Cat-Mood/) mostra a interface. A consulta de dados reais ocorre na página servida pela ESP32.

## Situação da integração

Os ajustes de 01/12/2026 incluem pinagem de bancada, leitura em mV, calibração por quatro pontos e animações dos quatro rostos do LCD.
Os 42 testes de lógica passaram no computador. A validação completa desta versão com Wi-Fi, painel e animações na ESP32 continua pendente. ThingSpeak está desativado.
Consulte [o registro de alterações](cat_mood_fw/ALTERACOES_BANCADA.md) e [a documentação do firmware](cat_mood_fw/README.md).