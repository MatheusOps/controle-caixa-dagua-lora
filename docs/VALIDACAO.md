> Atualização 18/11/2026: ver seção final 0.5. As seções iniciais registram a revisão de 02/11; boia, sensor e buzzer ganharam novos ensaios relatados, sem validação hidráulica.

# Validação e matriz de evidências

**Consolidado em 02/11/2026.** Separa o que foi executado nesta revisão, relatos do usuário e itens ainda não comprovados. Este documento substitui o status desatualizado da entrega inicial; [VALIDACAO_ORIGINAL.md](historico/VALIDACAO_ORIGINAL.md) permanece como registro histórico.

## Fontes e critérios

- ZIP 0.4 recebido e manifesto original: verificação de integridade dos 25 arquivos listados aprovada.
- Código lido: `src/main.cpp`, configuração, política, protocolo, testes e guias.
- Conversa compartilhada percorrida do planejamento inicial à última pendência: evidência de bancada relatada pelo usuário, sem medições independentes nesta revisão.
- Testes nativos reexecutados localmente em 02/11/2026, com saída capturada em [evidências](evidencias/testes-nativos-2026-11-02.txt).

**Não há placas conectadas neste ambiente.** A revisão atual não realizou testes elétricos, hidráulicos nem gravação física. Relatos de compilação de versões antigas não comprovam compilação cruzada da 0.4 nesta revisão.

## Executado nesta revisão

| Verificação | Resultado | Alcance |
|---|---|---|
| Manifesto original SHA-256 | 25/25 arquivos íntegros | Bytes recebidos iguais aos hashes do ZIP |
| `bash tests/run.sh` | Passou, exit code 0 | Host Linux; g++, OpenSSL, ASan e UBSan; LeakSanitizer desabilitado pelo próprio script |
| Política/protocolo | 57 verificações passaram | Partida/parada, prazos, falhas, manual, replay, sessões e serialização |
| Firmware simulado CASA | Passou | Autenticação e comportamento coberto pelos stubs |
| Firmware simulado CAIXA | Passou | Flags de sensores e autenticação |
| Firmware simulado BOMBA | Passou | Comando, sessão, expiração, retorno simulado e TX |
| BOMBA com `RELAY_BENCH_TEST=1` | Passou | Níveis HIGH desligado / LOW ligado simulados |
| Prazo de 600 s | Passou em simulação | Teste avança relógio artificial; não é espera de 10 min em hardware |
| Preservação de fontes/configuração/testes | Conferida | Sem correção de firmware nesta importação |
| Chave do ZIP | Zeros | Nenhuma chave privada personalizada identificada em `cfg::KEY` |

O teste de firmware inclui o código real com substitutos de Arduino, rádio e mbedTLS. HMAC usa OpenSSL no host. Não comprova SPI, RF, temporização física, watchdog real, GPIO, LEDs, estabilidade da fonte nem atuação do motor. Nem todas as transições da interface estão cobertas: P01/P02 continuam abertas.

## Matriz de bancada relatada no histórico

| ID | Teste | Evidência registrada | Situação |
|---|---|---|---|
| B01 | Executar firmware nos três ESPs | Logs No=1/2/3 e identificação por campos | Confirmado pelo usuário, versões do histórico |
| B02 | Rádio local inicializa | `radio=OK` | Confirmado; não basta para provar enlace |
| B03 | Enlace dos três nós | BOMBA: `estado=0 comando=0 falhas=0 casa=1 caixa=1` | Confirmado em bancada |
| B04 | Desligar/religar CAIXA em repouso | `caixa=1` passou a 0; usuário confirmou retorno | Confirmado em repouso |
| B05 | Desligar/religar CASA em repouso | Usuário: “deu certo, tanto caixa como casa” | Confirmado em repouso |
| B06 | Habilitar automático com OFF→ON | Após retirar/repor jumper, usuário confirmou “foi” | Confirmado com pinagem antiga; 0.4 tem pinos invertidos |
| B07 | Alternar manual e aceitar comando | CASA: `manual=1 bomba=1`, depois `manual=0 bomba=0` | Confirmado, inclusive depois da inversão 0.4 |
| B08 | Corte manual por tempo de 60 s | CASA: `manual=0 bomba=0 falhas=4` após funcionamento | Confirmado no limite antigo |
| B09 | Relé físico de bancada | Após corrigir ambiente para `bomba_bancada`, usuário: “agora sim, 100%” | Funcionamento confirmado por relato; sem oscilograma/ensaio de carga |
| B10 | Transição manual→AUTO cancela manual | Relato da última mensagem | Observado; retorno ao manual contém pendência |
| B11 | Primeiro clique após voltar de AUTO | Relato de clique não registrar ou precisar outro | Problema aberto, não aprovado |
| B12 | Alto-falante antigo | Medição de 17,4 Ω | Medição relatada; integração abandonada por ora |

## O que continua sem confirmação física

| Teste | Evidência atual | Próximo passo |
|---|---|---|
| Corte de 10 min após atualização | Simulação e configuração 600000; sem ciclo físico completo registrado | Ensaio integrado cronometrado |
| LEDs externos e códigos | Usuário disse que ainda não os havia ligado; não há confirmação posterior | Montar com resistores e testar indicações |
| Boia real em posições de demanda/cheio | Leitura 0/1 confirmada pelo usuário em 18/11 | Validar instalação hidráulica e estabilidade |
| FS300A real e adaptação elétrica | 0/3,17 V e pulsos com sopro confirmados em 18/11 | Medir funcionamento com água no ramal |
| Automático completo com água | Roteiro proposto, sem resultado registrado | Demanda→fluxo→cheio e falhas |
| Falta de fluxo inicial / perda posterior em hardware | Cobertura nativa parcial e roteiro | Ensaiar sem motor inicialmente e depois comissionar |
| Perda de comunicação durante bombeamento | Ensaios de repouso confirmados; não demonstram parada em carga | Interromper cada nó durante operação supervisionada |
| Manual sem CAIXA / CAIXA reiniciando | Regra e código, sem ensaio físico registrado | Resolver P02 e testar ambos |
| Boot/reset/brownout seguro do relé | Código e simulação, sem medições físicas completas | Medir níveis e estado do relé |
| Alcance, interferência e latência em campo | Bancada próxima apenas | Montagem definitiva, caixas fechadas |
| Alimentação e regulador sob picos | Sem medição registrada | 5 V/3,3 V durante TX e relé |
| Contator, retorno e proteções | Entradas em -1; potência não validada | Identificar, dimensionar e comissionar |
| Motor e hidráulica | Sem ensaio aprovado | Validar quadro, seco, vazão e tempos |
| Enchimento adicional | Configuração zero; reserva não medida | Manter zero até medir |
| Som final | Módulo ativo LOW testado diretamente; firmware 0.5 habilita | Confirmar alarme via firmware atualizado |

## Compilação para ESP32-C3

O documento original relata compilação da 0.1 em 08/10/2026 com Espressif32 6.9.0, Arduino ESP32 2.0.17 e toolchain RISC-V 8.4.0:

| Ambiente original | RAM estática | Flash |
|---|---:|---:|
| casa | 14732 bytes | 276980 bytes |
| caixa | 14732 bytes | 276734 bytes |
| bomba | 14732 bytes | 276764 bytes |

Esses números são históricos, não resultados medidos nesta revisão. PlatformIO não estava instalado neste ambiente; compilação cruzada atual dos quatro ambientes permanece pendente. Gravações físicas no histórico implicaram compilação no computador do usuário, mas não fornecem neste pacote logs completos/reproduzíveis de todos os ambientes da 0.4.

## Estado de liberação

Bancada parcialmente validada; **produção não liberada**. Ver [PENDENCIAS.md](PENDENCIAS.md). O roteiro [TESTES.md](TESTES.md) descreve testes a executar e não deve ser lido como lista de testes aprovados. Uma aprovação antiga não cobre automaticamente nova montagem, novo firmware ou motor conectado.

## Atualização 0.5 — 18/11/2026

Buzzer da CASA agora é módulo ativo LOW, alimentado em 3,3 V; saída digital em GPIO3, sem LEDC/PWM. Usuário confirmou som no teste direto I/O→GND. **Alarme executado pelo firmware 0.5 ainda não foi confirmado fisicamente.**

Boia e FS300A reais responderam no monitor da CAIXA: boia alterna demanda e cheio por relato; sensor apresentou pulsos ao soprar, `fluxo=1`, e zerou após parar. Adaptador resistivo medido em 0/3,17 V. Isso atualiza as linhas antigas sobre entradas totalmente não testadas: leitura elétrica de bancada aprovada por relato; ensaio hidráulico/automático integrado permanece pendente.

Testes nativos da 0.5: 57 verificações de política/protocolo e integração dos três papéis mais BOMBA de bancada passaram. Regressões específicas confirmam nível HIGH antes de OUTPUT, LOW durante alarme, HIGH ao silenciar, ausência de chamadas PWM/tone, silêncio estável, desabilitação e ausência de acesso ao áudio nos outros papéis. Saída capturada em `docs/evidencias/testes-nativos-2026-11-18.txt`. A seção de compilação anterior é histórica; resultado da tentativa atual está no registro da revisão.

Tentativa de compilação da CASA 0.5: PlatformIO Core 6.2.0 instalado em ambiente isolado. `pio run -e casa` ficou na instalação de `espressif32@6.9.0`, sem concluir a obtenção da plataforma; tentativa interrompida (exit 130). Não houve resultado de compilação cruzada nem binário ESP validado nesta revisão. O upload no PlatformIO do usuário compila a partir dos fontes.

## Atualização 0.5.2 — 18/11/2026

Usuário confirmou que o buzzer passou a funcionar após mudar VCC de 5 V para 3,3 V. Sequência integrada completa ainda precisa de ensaio. Relatou também partida ao baixar a boia com chave considerada OFF: posição elétrica, logs e atuação física ainda não esclarecidos; não considerar esse problema resolvido apenas pela nova revisão.

`bash tests/run.sh`: aprovado (99 verificações de política/protocolo; CASA, CAIXA, BOMBA e BOMBA bancada). Casos novos verificam reconhecimento ON→OFF, falhas Sensor/TimeLimit/Communication histórica, preservação de Actuator/comunicação atual, rejeição de comando antigo e heartbeat como rearme, bomba parada com demanda em OFF, manual sem espera entre partidas e intervalo automático preservado. Limites de 4 h automático e 10 min manual continuam cobertos em tempo simulado.

Não realizado: compilação ESP32 da 0.5.2, gravação e testes físicos das mudanças. P01 precisa de confirmação física; P02 segue aberta.

## Atualização 0.5.3 — 18/11/2026

`bash tests/run.sh` aprovado: 99 verificações de política/protocolo e quatro integrações. Simulação com parâmetros reais confirma partida automática sem cooldown, ausência de fluxo até 120 s, perda posterior por 30 s contínuos, chegada de fluxo antes do limite inicial, recuperação zerando contador e parada por cheio/OFF. Filtro de boia 2 s, requisitos de comunicação/rearme e limites 4 h/10 min preservados.

Não realizado: compilação ESP32 desta revisão, gravação ou ensaio hidráulico. Os tempos propostos não foram validados com a bomba real; usuário não forneceu tempo medido de chegada da água.
