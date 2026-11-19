# Histórico de versões

Reconstruído da conversa e do ZIP. Não contém fontes de cada revisão antiga nem commits retroativos inventados.

| Versão | Mudança registrada | Evidência/limite |
|---|---|---|
| 0.1 | Três firmwares, protocolo, política e testes; saída física desabilitada | Documento original relata compilação dos três alvos em 08/10/2026 |
| 0.1.1 | Tentativa de corrigir áudio por transições | Usuário ainda relatou erro residual de LEDC |
| 0.1.2 | Som desabilitado; driver habilitável em LEDC | Som adiado, sem integração física validada |
| 0.2 | `bomba_bancada`, relé ativo-baixo e JD-VCC/VCC separados | ZIP atualizado teria mantido o nome antigo |
| 0.3 | Manual de 60 s para 600 s; identificação da versão no monitor | Dez minutos cobertos por simulação; teste físico completo não registrado |
| 0.4 | CASA: chave=GPIO1, botão=GPIO0 | Restante da pinagem e protocolo preservados; comando e relé confirmados depois pelo usuário |
| Documentação — 02/11/2026 | Matriz de testes, pendências, arquitetura e guias consolidados | Firmware preservado; testes nativos reexecutados |

## 0.5 — 18/11/2026

- Buzzer ativo LOW habilitado somente na CASA, I/O no GPIO3, VCC em 3V3.
- Driver digital LOW/HIGH, sem LEDC ou tone; nível silencioso carregado antes de configurar OUTPUT, no começo de setup.
- Regressões de inicialização, transições, silêncio, pulso de alarme, desabilitação e isolamento entre papéis.
- Mantidos pinos de chave/LEDs/rádio, protocolo, políticas e limites. Regravar somente CASA.
- Registrado teste físico relatado da boia/FS300A e teste direto do buzzer. Integração do buzzer com firmware ainda precisa ser confirmada.

## 0.5.1 — 18/11/2026

- Limite automático ampliado de 3 h 15 min para 4 h (14.400.000 ms), por solicitação do usuário. Manual permanece em 10 min.
- Configuração e valor padrão da política alinhados; regressão com tempo simulado cobre limite anterior, 4 h menos 1 ms, desligamento e bloqueio em 4 h.
- Para aplicar, regravar BOMBA no mesmo ambiente já usado. CASA/CAIXA permanecem compatíveis; habilitação da saída física preservada.
- Testes nativos aprovados; compilação ESP32 e ensaio físico de quatro horas ainda pendentes.

## 0.5.2 — 18/11/2026

- ON→OFF reconhece falhas memorizadas de sensor/tempo e comunicação restabelecida, cancela manual e mantém a bomba parada. Falha de atuador/proteção local permanece bloqueada; indisponibilidade atual de comunicação continua indicada.
- Reconhecimento exige novo comando ON→OFF: heartbeat OFF e comandos antigos não limpam falhas.
- Removida espera de 60 s entre partidas no manual, por solicitação do usuário. Automático mantém 60 s, botão/chave mantêm debounce de 50 ms, manual mantém 10 min e automático 4 h.
- Testes nativos: 99 verificações de política/protocolo e quatro integrações aprovadas. Inclui parada/limpeza, não partida por boia em OFF, replay, heartbeat, proteção do atuador e nova partida manual sem espera.
- Regravar BOMBA no mesmo ambiente anterior; CASA/CAIXA compatíveis. Compilação ESP32 e validação física destas mudanças pendentes.

## 0.5.3 — 18/11/2026

- Removida espera mínima entre partidas automáticas: MIN_OFF_MS=0. Mantidos filtro da boia em 2 s, debounce de 50 ms e requisitos de comunicação/sensores/rearme.
- Tolerância inicial de fluxo: 30 s → 120 s. Perda de fluxo após confirmação: 5 s → 30 s contínuos, com reinício da contagem se o fluxo retornar.
- Regressões com parâmetros reais cobrem nova partida sem espera, fronteiras de 120/30 s, chegada tardia, retorno de fluxo, cheio e OFF. 99 verificações de política/protocolo e quatro integrações aprovadas.
- Regravar somente BOMBA; manual de 10 min e automático de 4 h preservados. Compilação ESP32 e ensaios físicos com água pendentes.
