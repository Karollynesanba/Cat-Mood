# CatMood

Vaso com rega por capilaridade, sensor de umidade e um gato que representa o estado da planta.

## Nomes do projeto

| Nome | Uso |
|---|---|
| CatMood | Projeto e texto da Story no Hackster |
| CatPop | Painel web e nome deste repositório |
| MoodCat | Rede Wi-Fi aberta criada pela ESP32 |
| catmood_fw | Pasta do firmware integrado em C++ |

## Arquivos e documentação

- [Firmware integrado](catmood_fw/) com sensor, LCD, painel e servidor web.
- [Instruções de configuração e gravação](catmood_fw/README.md).
- [Texto técnico para o Hackster](catmood_fw/docs/FIRMWARE_HACKSTER.md).
- [Documentação em PDF](catmood_fw/docs/CatMood-documentacao-atualizada.pdf).
- [Painel web](index.html).
- [Sketch base do painel](moodcat_web/moodcat_web.ino), mantido como referência da integração.

## Funcionamento

Conecte o celular à rede MoodCat da ESP32 e abra http://192.168.4.1.
O painel consulta GET /dados a cada segundo. O índice vai de 0 a 100 e depende da calibração.

- sede em índice <= 30.
- feliz em índice > 30 e < 70.
- encharcado em índice >= 70.
- erro quando faltar calibração ou houver leitura inválida. O JSON envia umidade como null.

O [site no GitHub Pages](https://karollynesanba.github.io/CatPop/) mostra a interface. A consulta de dados reais ocorre na página servida pela ESP32.

## Situação da integração

Pinos, modelo da placa, display e calibração precisam ser confirmados na montagem.
O build e os testes na ESP32 estão pendentes. ThingSpeak ainda está desativado.
Os resultados de testes informados no ZIP estão registrados na documentação do firmware.
Na importação, o teste de lógica compilou, mas a execução foi bloqueada pelo Windows.