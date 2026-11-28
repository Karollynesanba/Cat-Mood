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
- [Sketch base do painel](cat_mood_web/cat_mood_web.ino), mantido como referência da integração.

## Funcionamento

Conecte o celular à rede Cat Mood da ESP32 e abra http://192.168.4.1.
O painel consulta GET /dados a cada segundo. O índice vai de 0 a 100 e depende da calibração.

- sede em índice <= 30.
- feliz em índice > 30 e < 70.
- encharcado em índice >= 70.
- erro quando faltar calibração ou houver leitura inválida. O JSON envia umidade como null.

O [site no GitHub Pages](https://karollynesanba.github.io/Cat-Mood/) mostra a interface. A consulta de dados reais ocorre na página servida pela ESP32.

## Situação da integração

Pinos, modelo da placa, display e calibração precisam ser confirmados na montagem.
O build e os testes na ESP32 estão pendentes. ThingSpeak ainda está desativado.
Os resultados de testes informados no ZIP estão registrados na documentação do firmware.
Na importação, o teste de lógica compilou, mas a execução foi bloqueada pelo Windows.