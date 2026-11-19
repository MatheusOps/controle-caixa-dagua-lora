# CASA 0.5 — buzzer ativo em nível baixo

Atualização de 18/11/2026. A mudança habilita o módulo de buzzer já testado pelo usuário: apita com I/O no GND e silencia com I/O em 3V3. Não usa o alto-falante antigo de 17,4 Ω.

## Ligação confirmada

| Pino do módulo | CASA |
|---|---|
| VCC | 3V3 |
| GND | GND |
| I/O | GPIO3 |

Remover o jumper usado para testar I/O no GND antes de conectar ao GPIO3. Não deixar I/O preso ao GND/3V3 e ao GPIO ao mesmo tempo. Montar com alimentação desligada. A placa do módulo já tem driver; a ligação atual dispensa transistor/resistor externo de acionamento.

O firmware carrega HIGH (silêncio) antes de configurar GPIO3 como saída e faz isso no início de setup. Isso não comprova silêncio durante alimentação instável, reset ou fase anterior ao firmware; se ocorrer bipe nessa fase, avaliar pull-up externo de 10 kΩ de I/O a 3V3 e medir o conjunto.

## Atualizar somente CASA

1. Extrair o ZIP 0.5 em pasta nova e abrir `water-control`, que contém `platformio.ini`, no VS Code/PlatformIO.
2. Fechar o monitor com Ctrl+C.
3. Conectar CASA e conferir porta com `pio device list`.
4. No terminal PlatformIO, executar (COM6 era a porta anterior):

```bash
pio run -e casa -t upload --upload-port COM6
pio device monitor -p COM6 -b 115200
```

Identificação esperada:

```text
No=1 radio=OK SAIDA_FISICA=DESABILITADA chave=BANCADA
firmware=0.5 manualMaxSeg=600 som=ATIVO
buzzer=ATIVO_NIVEL_BAIXO GPIO=3 repouso=HIGH
```

`radio` e `chave` dependem da montagem/configuração. Não gerar chave nova só para esta atualização: CASA precisa continuar usando a mesma chave de CAIXA/BOMBA. O pacote contém chave de bancada em zeros. Caso a instalação já use chave privada, conservar a chave local na configuração antes de compilar, sem enviá-la ao GitHub.

CAIXA e BOMBA existentes não precisam de atualização. Pinos, protocolo, limites e liberação de potência permanecem como antes; não escolher upload genérico de todos os ambientes.

## Comportamento e teste integrado

Bipe de 150 ms a cada 10 s quando existe falha não silenciada. Não há bipe de partida nem som contínuo normal. Com AUTO ligado, clique no botão silencia o alarme. Nova combinação de falhas reativa o aviso. Em manual, botão permanece dedicado a ligar/parar; não silencia.

Com bornes do relé vazios e motor/contator desconectados, deixe só CASA ligada para observar alarme de comunicação. Deve ocorrer um bipe a cada janela de 10 s e LED de falha. Depois alimente os pares e aguarde reconhecimento; sem falhas o som para. Para silenciar por botão em AUTO, reconhecer a BOMBA e usar condição de falha sem demanda de partida. Não interpretar LED apagado como garantia de parada física.

O teste direto do módulo passou por relato. O teste do buzzer com este firmware só será considerado aprovado após confirmação do usuário.

## Registro das entradas da CAIXA — 18/11/2026

Boia alternou `boiaBaixa=0/1`; usuário depois confirmou retorno ao estado cheio. Sensor produziu `fluxo=1`, com exemplos de `pulsosRamal=152`, `237`, `245` e `279`; cessando o sopro, voltou a `fluxo=0 pulsosRamal=0`.

Adaptador efetivamente usado: sensor em 5 V; resistor de 1 kΩ entre +5 V e amarelo; amarelo → 5 kΩ → junção de sinal → 10 kΩ → GND; junção → GPIO1 da CAIXA. Tensão relatada na junção: 0/3,17 V. Não substituir automaticamente pelos circuitos alternativos antigos dos guias. Medições com multímetro e teste por sopro não validam transientes, cabos longos, interferência ou vazão no ramal hidráulico.
