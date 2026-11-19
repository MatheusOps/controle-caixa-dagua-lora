# Controle de caixa d’água com ESP32-C3 e LoRa

Três ESP32-C3 (**CASA**, **CAIXA** e **BOMBA**) comunicam-se por LoRa para monitorar e comandar o enchimento de uma caixa d’água. Firmware **0.5.3**, baseado no ZIP 0.4; automático com limite de **4 horas**, reconhecimento de falhas em ON→OFF e nenhum intervalo mínimo entre partidas em **18/11/2026**. Para aplicar estas mudanças, regrave a **BOMBA**, usando o mesmo ambiente que ela já utiliza; CASA e CAIXA continuam compatíveis. O manual permanece em 10 minutos.

**Situação: protótipo de bancada.** Comunicação e comando manual do relé foram confirmados no histórico do usuário. Hidráulica, contator, proteções e motor ainda não têm validação registrada. A revisão 0.5 habilita o buzzer ativo LOW da CASA; regras da BOMBA e protocolo não foram alterados.

## Atualização 0.5.3 — automático e tolerância de fluxo

Com AUTO armado e comunicação/sensores válidos, demanda da boia inicia a bomba sem espera mínima entre partidas (`MIN_OFF_MS=0`). A boia ainda precisa de 2 s estáveis; transmissão e reconhecimento por LoRa têm latência. Após ligar, há até **120 s** para aparecer fluxo; depois de confirmado, uma ausência contínua de **30 s** desliga e bloqueia por Sensor. Se o fluxo retornar antes disso, a contagem é zerada. Cheio ou OFF continuam mandando parar sem aguardar esses prazos. Falhas bloqueadas continuam exigindo reconhecimento; a revisão não autoriza partidas sem comunicação.

Tempos escolhidos para atender ao pedido do usuário; testes físicos com água e compatibilidade com operação a seco da bomba ainda pendentes. Regravar somente **BOMBA**, no ambiente já usado. Manual 10 min e automático 4 h preservados.

## Atualização 0.5.2 — reconhecimento de falhas e manual

Passar a chave de ON para OFF para a bomba, cancela o pedido manual e limpa falhas memorizadas de sensor, tempo e comunicação já restabelecida. Falha de atuador continua bloqueada; perda de comunicação ainda ativa continua indicada. A limpeza acontece quando a BOMBA recebe o novo comando. Permanecer em OFF não limpa falhas repetidamente.

No manual, um novo clique pode ligar novamente sem esperar 60 s; o segundo cancela. Na 0.5.2 o automático mantinha 60 s; a 0.5.3 também remove essa espera. Botão e chave continuam filtrados em 50 ms, e há latência do rádio. Regravar somente a **BOMBA**, no mesmo ambiente utilizado antes; CASA e CAIXA são compatíveis.

## Atualização 0.5.1 — limite automático

A BOMBA desliga e registra `TimeLimit` ao completar quatro horas contínuas no automático. O limite manual permanece em dez minutos. Testes nativos verificam funcionamento após o limite antigo, até um milissegundo antes de quatro horas e desligamento/bloqueio no limite. Ensaio físico de quatro horas e compilação ESP32 desta revisão ainda pendentes.

## Atualização 0.5 — buzzer da CASA

Módulo com VCC=3V3, GND=GND e I/O=GPIO3. LOW apita, HIGH silencia; sem PWM. Um bipe de 150 ms a cada 10 s em falha não silenciada; em AUTO, clique silencia. [Guia e gravação](docs/BUZZER_CASA.md). Boia e leitura elétrica do FS300A passaram no teste de bancada relatado em 18/11/2026; hidráulica ainda pendente.

## Navegação

| Preciso de… | Documento |
|---|---|
| Saber o que realmente foi testado | [Validação e matriz de testes](docs/VALIDACAO.md) |
| Saber o que falta e os problemas conhecidos | [Pendências](docs/PENDENCIAS.md) |
| Entender estados e comunicação | [Arquitetura e protocolo](docs/ARQUITETURA.md) |
| Componentes e parâmetros | [Hardware e configuração](docs/HARDWARE_CONFIGURACAO.md) |
| Montagem elétrica de baixa tensão | [Ligações](docs/LIGACOES.md), [montagem integrada](docs/MONTAGEM_INTEGRADA.md), [painel da CASA](docs/PINAGEM_CASA.md) |
| Compilar e gravar | [Instalação](docs/INSTALACAO.md) |
| Executar os ensaios pendentes | [Roteiro de testes](docs/TESTES.md) |
| Histórico e decisões | [Changelog](CHANGELOG.md), [contexto](docs/CONTEXTO.md) |
| Chaves e limites operacionais | [Segurança](SECURITY.md) |

## Funcionamento

| Nó | ID | Componentes | Responsabilidade |
|---|---:|---|---|
| CASA | 1 | Chave, botão, dois LEDs e buzzer ativo LOW | Solicitar modo e acompanhar comando/falhas |
| CAIXA | 2 | Boia e FS300A no ramal | Informar demanda e presença de fluxo |
| BOMBA | 3 | Relé; retornos opcionais não configurados | Decidir localmente, contar prazos e interromper comando |

No automático, a boia solicita enchimento e encerra ao indicar cheio. Exige informações recentes da CASA e CAIXA. O atraso adicional está em **zero**. O FS300A detecta água em seu ramal; não mede litros totais da caixa.

Com automático desativado, um clique solicita manual de emergência e outro cancela, inclusive pedido pendente. Manual pode operar sem boia, fluxo ou resposta da CAIXA; mantém autorização da CASA, limite de **10 minutos**, proteção local quando instalada. Não há espera mínima entre partidas no manual; a filtragem do botão permanece em 50 ms. Há uma divergência conhecida para reinício da CAIXA no manual: [P02](docs/PENDENCIAS.md).

Trocar a chave cancela manual. Reiniciar CASA/BOMBA não recupera a sessão anterior. Automático exige observar OFF antes de ON e reconhecer a BOMBA. Retransmissões não devem renovar a duração da sessão.

## Pinagem atual

Números são GPIOs, não posições físicas. **Na CASA 0.5: chave=GPIO1 e botão=GPIO0.**

| Nó | Função | GPIO |
|---|---|---:|
| CASA | Chave automática | 1 |
| CASA | Botão manual | 0 |
| CASA | LED de comando / LED de falhas | 20 / 21 |
| CASA | I/O do buzzer ativo LOW | 3 |
| CAIXA | Boia / fluxo adaptado para 3,3 V | 0 / 1 |
| BOMBA | IN1 do relé | 0 |

Rádio nos três nós: SCK=4, MISO=5, MOSI=6, NSS=7, RST=10; DIO0 sem ligação. Rádio em **3,3 V**, nunca 5 V. Cada LED usa resistor próprio. Botões e boia são contatos de baixa tensão; o FS300A precisa de interface de sinal validada.

## Compilar, testar e gravar

Abra a raiz deste repositório no PlatformIO: ela contém `platformio.ini`.

```bash
# Compila, sem gravar placas.
pio run
pio run -e bomba_bancada
# Linux/WSL com g++ e libssl-dev instalados.
bash tests/run.sh
```

Grave um ambiente por placa, com o monitor fechado:

```bash
pio run -e casa -t upload --upload-port COM6
pio run -e caixa -t upload --upload-port COM7
pio run -e bomba_bancada -t upload --upload-port COM3
```

Portas são referências históricas: confira com `pio device list`. Upload genérico de todos os ambientes numa placa sobrescreve cada versão com a seguinte.

**`bomba` mantém o relé desabilitado. `bomba_bancada` habilita o pino exclusivamente para módulo com seis bornes vazios, sem contator/motor.** `SAIDA_FISICA=DESABILITADA` pode coexistir com `RELE_BANCADA=HABILITADO`: liberação de produção e bancada são distintas.

## O que já foi verificado

- **Reexecutado em 02/11/2026:** 57 verificações de política/protocolo e simulações CASA, CAIXA, BOMBA e BOMBA de bancada; sanitizadores de memória/comportamento; todos passaram. [Saída capturada](docs/evidencias/testes-nativos-2026-11-02.txt).
- **Confirmado pelo usuário no histórico:** comunicação, desconexão/reconexão da CASA e CAIXA em repouso, chave, comando manual, corte pelo limite antigo de 60 s e acionamento do relé após gravar `bomba_bancada`.
- **Pendente:** corte físico de 10 min, LEDs externos, áudio via firmware, automático integrado, alcance definitivo, hidráulica, proteções e motor.
- **Problema aberto:** primeiro clique manual após alternar automático. Não foi corrigido nesta importação.

## Limites

`OUTPUT_ENABLED=false`, `COMMISSIONING_VALIDATED=false`, `SPEAKER_ENABLED=true` somente na CASA; retorno do contator e entrada local de proteção em `-1`. Tempos hidráulicos são demonstrativos. Sem retorno físico, telemetria e LED indicam comando, não motor girando. Não há contador de partidas/hora, medição de volume total nem detecção de todos os defeitos de boia.

Chave HMAC original: zeros, pública/de bancada. O gerador altera `config.h`, que é rastreado: não publicar chave privada. Ver [SECURITY.md](SECURITY.md).

## Procedência e licença

`src/`: firmware; `include/`: configuração, política e protocolo; `lib/LoRa/`: Arduino-LoRa 0.8.0 com licença MIT; `tests/`: testes nativos; `docs/`: documentação.

O ZIP foi conferido contra o manifesto: 25 arquivos íntegros. A importação inicial preservou firmware e testes; a revisão 0.5 altera configuração, driver de áudio e regressões, mantendo biblioteca, política e protocolo. Os documentos originais estão em [docs/historico](docs/historico). O manifesto da raiz descreve a entrega documentada, excluindo a si próprio.

Nenhuma licença para o código autoral foi escolhida automaticamente. A MIT em `lib/LoRa` aplica-se à dependência, não ao restante do projeto.
