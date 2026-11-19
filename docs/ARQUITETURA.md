# Arquitetura, estados e protocolo — código 0.5.3

## Organização

Um `src/main.cpp` é compilado com `NODE_ROLE=1`, `2` ou `3`. `policy.h` concentra decisões independentes de hardware; `protocol.h` serializa quadros e controla respostas/desafios; `config.h` fixa pinos e limites. Arduino-LoRa 0.8.0 está incluída em `lib/LoRa`.

```mermaid
flowchart TD
  H["CASA: chave e botão"] -->|"Autorização e pedido manual"| P["BOMBA: política e prazos"]
  T["CAIXA: boia e fluxo"] -->|"Demanda e presença de água"| P
  P -->|"Consultas e estado"| H
  P -->|"Consultas e confirmação"| T
  P --> R["Relé de comando"]
  R -. "Etapa futura, não validada" .-> M["Contator e motor"]
```

A BOMBA toma a decisão final. Não depende de a CASA enviar uma parada ao fim do limite: os prazos são locais. A interface mostra comando conhecido; sem sensores de retorno não prova motor girando.

## Política e estados

| Valor `estado` | Nome | Significado |
|---:|---|---|
| 0 | Stopped | Parado |
| 1 | AutoWaiting | Automático aguardando condições |
| 2 | Starting | Partida, aguardando fluxo |
| 3 | Filling | Enchendo com fluxo reconhecido |
| 4 | Extra | Enchimento adicional temporizado, atualmente desabilitado |
| 5 | Manual | Sessão manual |
| 6 | Locked | Bloqueio por falha |

Automático requer CASA recente, CAIXA recente, sensores prontos, demanda, ausência de bloqueio. Não há espera mínima entre partidas. Falta de fluxo inicial tem prazo de 120 s; perda posterior precisa durar 30 s contínuos. Retorno do fluxo reinicia a contagem de perda. Cheio encerra imediatamente com `EXTRA_FILL_MS=0`. Se habilitado no futuro, o prazo extra começa uma vez e não reinicia por oscilações.

Manual requer CASA recente, pedido explícito novo, proteção local válida, ausência de falha de atuador. Não há intervalo mínimo entre partidas manuais; a 0.5.3 também remove a espera no automático. Não exige fluxo ou CAIXA recente. Limite de 600 s é contado desde a partida, não desde o clique pendente. `clearForManual` permite contornar falhas de sensor/comunicação/tempo, preservando-as como indicação; falha de atuador continua impeditiva. Reinício reconhecido da CAIXA é uma exceção na implementação: [P02](PENDENCIAS.md).

Rearme automático: ação deliberada OFF→ON, com condições válidas. Falha de atuador não é liberada por esse ciclo; requer correção e reinício da BOMBA. Retorno de comunicação não deve recuperar manual antigo.

### Reconhecimento de falhas em OFF

Desde 0.5.2, novo comando válido ON→OFF chama `clearForOff`: mantém bomba parada, cancela manual e limpa Sensor/TimeLimit e Communication histórica quando CASA está válida. Actuator permanece bloqueado, e uma proteção local inválida continua causando falha. Rádio indisponível volta a acusar Communication; a CASA também mantém seu aviso enquanto não recebe a BOMBA. Heartbeat, comando antigo, mudança da boia ou permanência em OFF não fazem reconhecimento automático. OFF→ON permite nova tentativa, respeitando os requisitos do automático.

## Máscara de falhas e LEDs

| Bit / valor decimal | Categoria | LED 2 |
|---:|---|---:|
| 1 | Comunicação | 1 flash |
| 2 | Sensores / fluxo | 2 flashes |
| 4 | Tempo máximo | 3 flashes |
| 8 | Atuador / proteção local | 4 flashes |

Valores combinam por OR: `falhas=5` representa comunicação e tempo, não código 5 de LED. Flashes duram 100 ms, separados em posições de 400 ms; códigos alternam em janelas de 7 s. LED 1 faz duas piscadas ao reconhecer habilitação automática e acende com comando recente conhecido. Na CASA, buzzer ativo LOW habilitado em GPIO3: bipe de 150 ms por janela de 10 s em falha. Clique em AUTO silencia; nova máscara de falhas reativa. Usa digitalWrite, sem PWM/LEDC.

## Comunicação

LoRa direto, sem LoRaWAN/gateway. Configuração: 433 MHz, SF7, largura de banda 125 kHz, coding rate 4/5, TX 10 dBm, sync word 0x37, CRC habilitado e SPI de 4 MHz. DIO0 não conectado: recepção consultada pelo loop.

A BOMBA consulta CASA a cada ciclo de 60 s e CAIXA aproximadamente 2 s depois, com até duas novas tentativas por nó dentro do ciclo. Resposta ao desafio tem janela de 4 s. Somente resposta válida ao desafio atual renova a validade de 75 s; eventos não renovam esse prazo. Há retransmissão de eventos limitada a quatro tentativas, nominalmente a cada 800 ms com pequeno atraso aleatório.

Boia é filtrada por 2 s; fluxo contado em janelas de 1 s, limiar de 2 pulsos. Mudanças geram eventos sem esperar o próximo minuto. A fila TX possui um único item: comportamento sob concorrência, perda e saturação precisa de ensaio. Timeout TX de 1 s marca falha de rádio; não existe rotina de recuperação automática completa do rádio.

## Quadro de 63 bytes

Inteiros multibyte são serializados em little-endian. Corpo de 47 bytes e tag de 16 bytes do HMAC-SHA256.

| Offset | Bytes | Campo |
|---:|---:|---|
| 0 | 2 | Magic 0x57, 0x43 |
| 2 | 1 | Versão do protocolo: 1 |
| 3 / 4 / 5 | 1 cada | Origem / destino / tipo |
| 6 | 8 | Sessão de boot do emissor |
| 14 | 4 | Sequência |
| 18 | 8 | Sessão da BOMBA |
| 26 | 4 | Desafio/token |
| 30 | 4 | Identificador de comando |
| 34 | 2 | Flags |
| 36 | 4 | Pulsos |
| 40 | 2 | Máscara de falhas |
| 42 | 1 | Estado |
| 43 | 4 | Tempo restante em ms |
| 47 | 16 | Tag HMAC |

Tipos: Poll=1, Reply=2, Event=3, Status=4. IDs dos nós: CASA=1, CAIXA=2, BOMBA=3. Flags: Auto=1, Manual=2, Demand=4, Flow=8, Ready=16, Running=32, LocalGood=64, PhysicalEnabled=128.

A sequência deve avançar; mensagens antigas/duplicadas não são comandos novos. Sessão da BOMBA e desafio vinculam respostas ao ciclo atual. Comando identificado impede que retransmissão de LIGAR renove o cronômetro. HMAC autentica, mas não cifra. Identificador de instalação separado, mencionado no planejamento inicial, não está implementado no quadro: ver [SECURITY.md](../SECURITY.md).

## Retornos e registros

`radio=OK` confirma inicialização do rádio local, não enlace. `casa=1`/`caixa=1` na BOMBA indicam respostas dentro do prazo. `bombaConhecida=1` na CASA indica estado conhecido recente. Logs periódicos saem a cada 5 s.

A linha periódica da BOMBA imprime `policy.faults`; mensagens de rádio usam também `reportedFaults`, que acrescenta indisponibilidades atuais. Na CASA, o log imprime `remoteFaults`, enquanto o LED também considera indisponibilidade detectada localmente. Assim, `falhas=0` isolado não prova comunicação. A interpretação deve incluir os outros campos.
