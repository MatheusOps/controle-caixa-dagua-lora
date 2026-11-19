> Atualização 0.5: regrave somente CASA para o buzzer. [Instruções e teste](BUZZER_CASA.md). A inversão da chave/botão continua igual à 0.4.

# Painel da CASA — versão 0.5

Montar com alimentação desligada. Não mudar o rádio já validado. GPIO é o número impresso no pino da placa, não sua posição física.

| Componente | Montagem |
|---|---|
| Chave fixa liga/desliga | Entre GPIO1 e GND |
| Botão momentâneo normalmente aberto | Entre GPIO0 e GND |
| LED 1 (comando da bomba) | GPIO20 → resistor 470 Ω a 1 kΩ → ânodo LED; cátodo → GND |
| LED 2 (falhas) | GPIO21 → resistor 470 Ω a 1 kΩ → ânodo LED; cátodo → GND |
| Buzzer ativo LOW com driver | VCC → 3V3; GND → GND; I/O → GPIO3 |

Cada LED usa seu próprio resistor. Em LED novo com pernas intactas, a longa costuma ser ânodo; a curta/lado achatado costuma ser cátodo. Confirmar se os terminais já foram cortados. Duas cores iguais não são problema: identificar pela posição.

A chave e o botão são contatos secos; não ligar 5 V, 3V3 ou rede elétrica neles. O firmware usa pull-up e interpreta fechamento para GND.

## Rádio da CASA (sem mudanças)

| Rádio | ESP |
|---|---|
| 3V3 | 3,3 V regulados |
| GND | GND |
| SCK | GPIO4 |
| MISO | GPIO5 |
| MOSI | GPIO6 |
| NSS | GPIO7 |
| RST | GPIO10 |
| DIO0 | Sem ligação |

## O que o painel faz

- Chave aberta: automático desativado; botão controla sessão manual.
- Chave fechada: automático habilitado, depois de observar OFF e reconhecer a BOMBA.
- Botão em manual: um clique solicita ligar; outro solicita parar, inclusive durante espera de partida.
- Botão em automático: silencia o alarme; não força partida.
- Trocar a chave cancela sessão manual.
- Manual tem limite de 10 minutos contado na BOMBA. Na 0.5.3 não há intervalo mínimo entre partidas no manual nem no automático; debounce de 50 ms permanece.
- LED 1 pisca duas vezes ao habilitar AUTO, fica apagado aguardando e acende quando há comando de bombeamento confirmado e recente. Sem retorno físico, não prova motor funcionando.
- LED 2 usa 1/2/3/4 flashes para comunicação/sensores/tempo/atuador. A categoria numérica do monitor é máscara binária: falhas=4 significa tempo; o LED faz 3 flashes para essa categoria.

## Gravação

Abrir a pasta desta versão no PlatformIO. Um ESP por vez, monitor fechado.

CASA (porta anterior COM6):

`pio run -e casa -t upload --upload-port COM6`

BOMBA (porta anterior COM3), somente relé com todos os bornes vazios:

`pio run -e bomba_bancada -t upload --upload-port COM3`

Se as portas mudarem, atualizar os comandos após pio device list. Para quem já gravou a versão 0.3, somente a CASA precisa ser regravada. BOMBA e CAIXA mantêm as mesmas funções e protocolo. Na inicialização da CASA atualizada deve aparecer firmware=0.5 manualMaxSeg=600 som=ATIVO. BOMBA de bancada imprime adicionalmente RELE_BANCADA=HABILITADO. Nunca ligar contator/motor no ambiente de bancada.
