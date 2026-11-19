> Este é um **roteiro**, não um relatório de aprovação. Consulte [VALIDACAO.md](VALIDACAO.md) antes de repetir testes já aprovados.

# Bancada e comissionamento

## Antes de energizar

1. Conferir polaridade, ausência de curtos, pinagem e antenas.
2. Usar fonte isolada e manter a potência da bomba desconectada.
3. Medir 5 V e 3,3 V, inclusive durante transmissão.
4. Confirmar que nenhuma entrada do ESP ultrapassa 3,3 V no circuito projetado.
5. Identificar os contatos da boia e entrada/jumper do módulo de relé.
6. Identificar alto-falante antes de ligar; o módulo atual é ativo LOW e usa GPIO3; o alto-falante antigo não entra na montagem.
7. Manter `OUTPUT_ENABLED=false`. Nunca testar a primeira versão em motor conectado.

## Testes de rádio/IO

| Teste | Resultado esperado |
|---|---|
| Ligar CASA e BOMBA, antenas conectadas | Primeiro poll estabelece sessão; estado conhecido no USB |
| Ligar CAIXA | Segundo poll confirma sensores após estabilização |
| Chave inicialmente ON | Não inicia automático até OFF->ON |
| OFF->ON com comunicação válida | Duas piscadas no LED 1; automático fica habilitado |
| Simular boia pedindo água | Comando lógico de partida; LED 1 acende após confirmação |
| Simular pulsos de 3,3 V no GPIO1 da CAIXA | Fluxo reconhecido; registrar número de pulsos no ramal |
| Simular cheio | Parada, inicialmente sem atraso adicional |
| OFF durante enchimento | Parada por evento imediato, repetido se necessário |
| OFF e um clique | Manual temporário mesmo sem resposta da CAIXA |
| Segundo clique | Parada; mensagens repetidas não religam |
| Aguarde 10 min no manual de bancada | Tempo máximo interrompe; não renova por heartbeat |
| Parar e solicitar nova partida em seguida | Sem espera mínima na 0.5.3; segundo clique cancela |

Pulsos de teste devem respeitar 3,3 V e usar GND comum, nunca rede elétrica. O LED indica comando lógico, não motor. Nos ambientes normais a saída física está desabilitada; `bomba_bancada` permite o relé vazio, sem contator/motor.

## Testes de falha obrigatórios

| Falha simulada | Resultado esperado |
|---|---|
| Cortar energia da CAIXA durante AUTO | Parada ao expirar resposta; no máximo 75 s desde última resposta válida, mais pequena latência do loop/atuador |
| Cortar energia da CASA durante qualquer operação | Parada ao expirar autorização |
| CAIXA indisponível no MANUAL | Sessão continua até clique, limite ou outra proteção |
| BOMBA reinicia | Saída segura; sessão manual não retorna |
| CASA reinicia com chave ON | Exige OFF->ON e não repete manual |
| CAIXA reinicia durante AUTO | Bloqueia ciclo ao detectar nova sessão; exige rearme |
| Sem fluxo na partida | Falha após prazo de bancada; não tentar continuamente |
| Perda de fluxo após confirmação | Evento de falta de fluxo provoca parada após prazo configurado |
| Evento de fluxo perdido no rádio | Heartbeat detecta depois; este atraso NÃO é proteção local contra seco |
| Boia oscila durante enchimento adicional | Cronômetro adicional não reinicia |
| Repetir LIGAR com mesmo identificador | Não reinicia o tempo máximo |
| Entregar LIGAR antigo depois de DESLIGAR | Mensagem antiga rejeitada |
| Repetir resposta velha de heartbeat | Não renova validade |
| Resposta a desafio vencido | Rejeitada |
| Proteção local abre | Circuito físico interrompe mesmo com ESP congelado; entrada opcional informa falha |
| Contator não responde, com retorno instalado | Falha após prazo de confirmação |

No rádio real há interferência, perdas e atrasos; medir o pior caso. Pedido de parada sem confirmação deixa estado desconhecido, não presumidamente desligado. A parada física garantida requer dispositivo local independente.

## Teste hidráulico supervisionado

- Medir vazão máxima da tubulação principal e mínima/máxima do ramal do FS300A.
- Confirmar ramal dentro de 1–60 L/min, incluindo partida e alterações de consumo.
- Verificar instalação, seta, pressão, vedação e ausência de sifão/fluxo persistente após parar.
- Medir tempo até água chegar, tempo de drenagem após parada e ruído de pulsos com bomba desligada.
- Ajustar limiar de pulsos e janela sem gerar falso fluxo por interferência.
- Ajustar início/fim da boia; medir reserva até extravasor. Atraso adicional fica zero até essa medição.
- Validar proteção contra seco junto da bomba. Se chegada da água demora mais que o tempo de seco permitido, o sensor da caixa não resolve essa proteção.
- Medir tempo de enchimento com consumo normal e com consumo máximo esperado; definir limite por ciclo.
- Ajustar intervalo entre partidas e limite de regime de trabalho ao fabricante. A 0.5.3 não impõe intervalo mínimo e não implementa contador de partidas por hora.

## Antes de liberar o relé real

1. Confirmar driver de IN e estado desligado no boot, reset, brownout e perda de fonte.
2. Confirmar comando e desligamento do contator, proteção de motor, seco, seccionamento e parada local.
3. Montar/validar quadro de potência com profissional qualificado.
4. Definir todos os tempos; não manter valores demonstrativos por conveniência.
5. Gerar chave privada comum aos três nós; recompilar/gravar todos.
6. Somente após esses passos, editar `COMMISSIONING_VALIDATED=true` e `OUTPUT_ENABLED=true`.
7. Executar novamente os testes físicos de falta de energia/comunicação com supervisão e meios locais de parada.

Um limite manual de dez minutos não é automaticamente seguro: a caixa pode já estar cheia e a origem pode estar seca. Verificar antes de cada acionamento de emergência.

## Testes automatizados

`bash tests/run.sh`

Os testes nativos verificam a política/protocolo com sanitizadores de memória/comportamento. Testes não substituem medição de hardware, ensaio do quadro ou validação hidráulica. Ver `VALIDACAO.md` para o resultado desta entrega.

## Tempos 0.5.3 — ensaios a executar em bancada

- AUTO armado, cheio→demanda estável: inicia sem cooldown; filtro de boia continua 2 s, com latência LoRa.
- Sem fluxo desde a partida: permanece ligada antes de 120 s, desliga/bloqueia no limite.
- Com fluxo já confirmado: interrupção menor que 30 s não desliga; retorno zera contagem; ausência contínua de 30 s desliga/bloqueia.
- OFF ou cheio para durante qualquer janela; ON→OFF limpa falha de sensor.

Estes prazos não substituem proteção contra operação a seco e dependem de validação no conjunto real.
