# Pendências e próximos passos

Atualização: 18/11/2026. Revisão 0.5.2 reconhece falhas em ON→OFF e remove intervalo mínimo no manual. P01 segue dependendo de confirmação física; P02 não foi corrigida. Não repetir testes já aprovados sem mudança relevante; usar ensaio integrado para fechar o que falta.

## Problemas e divergências abertas

### P01 — Primeiro clique após alternar automático

**Prioridade alta — relatado pelo usuário, causa não confirmada.** Manual liga; habilitar automático cancela; ao desligar automático e clicar para manual, às vezes não aparece pedido e seria necessário outro clique.

Esperado na 0.5.2: clique único registra pedido sem espera de 60 s no manual; outro clique cancela. Filtragem de 50 ms preservada. Investigar com logs dos dois nós e timestamps: bordas filtradas, troca de modo, ID de comando, estado pendente e confirmação. Na 0.5.3 não há espera mínima; distinguir filtro de 50 ms, latência de rádio e log de 5 s de perda real do evento. O código `applyPumpInfo()` pode cancelar pedido quando recebe confirmação sem Running/Manual; essa interação merece teste, mas não constitui causa demonstrada.

**Aceite:** sequência repetível manual→AUTO→OFF→clique deixa pedido registrado uma vez, inicia sem espera mínima no manual quando permitido e segundo clique cancela, sem partida por mensagem antiga.

### P02 — Reinício da CAIXA interrompe também o manual

**Prioridade alta — divergência encontrada por leitura de código.** A regra combinada permite manual sem CAIXA. Em `receivePump()`, qualquer `reboot` reconhecido com `policy.running` chama `trip(Communication)`, inclusive se a origem é Tank e o estado é Manual. Logo, CAIXA ausente não impede manual, mas CAIXA voltando com nova sessão pode interrompê-lo. Não é apenas uma hipótese do rádio: o caminho condicional está no código; ensaio físico desse cenário não foi registrado.

**Aceite:** decidir e documentar a regra desejada; criar regressão para reinício da CAIXA no manual e no automático; preservar parada por perda/reinício da CASA/BOMBA.

### P03 — Segredo dentro de arquivo rastreado

Gerador altera `include/config.h`. Antes de uso real, separar segredo privado e evitar commit acidental. Configuração publicada continua com zeros. Ver [SECURITY.md](../SECURITY.md).

### P04 — Fila TX única e concorrência

Fila tem um único quadro pendente. Ensaiar eventos simultâneos, confirmação, retries, atraso e perda, observando prioridade de parada e eventual sobrescrita. Não foi demonstrada falha neste preparo; cobertura de robustez ainda insuficiente.

## Entregas antes do motor

- [x] Importar ZIP e verificar os 25 hashes originais.
- [x] Preservar firmware, configuração, dependência e testes.
- [x] Reexecutar testes nativos com sanitizadores.
- [x] Consolidar documentação e separar evidência histórica de simulação.
- [ ] Compilar os quatro ambientes ESP32-C3 nesta revisão e guardar logs/versões.
- [ ] Resolver P01 e P02 com regressões e teste integrado.
- [ ] Confirmar em hardware o corte de 600 s, sem renovação por heartbeat.
- [ ] Montar e confirmar LEDs externos, duas piscadas, estado conhecido/desconhecido e códigos combinados.
- [x] Boia mudou demanda no monitor e usuário confirmou retorno à posição de cheio; ensaio físico de bancada relatado em 18/11/2026.
- [x] Adaptador resistivo mediu 0/3,17 V e ESP contou pulsos com sopro em 18/11/2026. Ensaios hidráulicos, ruído e instalação definitiva permanecem pendentes.
- [ ] Instalar sensor no ramal, medir fluxo e cessação após desligar.
- [ ] Ensaiar AUTO completo: demanda, fluxo, cheio, ausência/perda de fluxo e rearme.
- [ ] Cortar energia/rádio de CASA e CAIXA durante operação; reiniciar cada nó; registrar parada/retomada.
- [ ] Validar fonte/regulador, boot/reset/brownout, ruído e estado físico do relé.
- [ ] Testar alcance definitivo, obstáculos e caixas fechadas; medir latência e perdas.
- [ ] Confirmar dados da bomba, fonte de água, contator e tensão de bobina.
- [ ] Dimensionar/validar comando e proteções locais independentes, incluindo seco e parada local.
- [ ] Medir reserva acima da boia, vazão máxima, enchimento/drenagem e definir tempos.
- [ ] Gerar segredo privado e gravar os três nós na cópia de instalação.
- [ ] Somente após comissionamento, avaliar liberação de produção com profissional responsável.

## Melhorias posteriores

- [ ] Contador de partidas por hora, previsto no planejamento, ainda ausente.
- [ ] Melhor diagnóstico de boia/cabo: uma entrada simples não distingue todos os defeitos.
- [ ] Retorno de contator e entrada local isolada, se instalados, com ensaios.
- [x] Módulo buzzer novo confirmado em 3,3 V, acionamento I/O baixo.
- [ ] Confirmar padrão de alarme e silenciamento depois de gravar CASA 0.5; alto-falante antigo não será ligado direto.
- [ ] Registro de ensaios de duração/temperatura, ambiente externo e proteção contra surtos.
- [ ] Definir licença do código autoral e eventual abertura pública por decisão do proprietário.

## Como registrar cada teste

Data, versão/commit, placa/nó, configuração relevante, montagem, passos, resultado esperado, resultado observado, log/medição, responsável e conclusão. Usar “passou” somente com evidência; simulação não aprova hidráulica/eletricidade.
