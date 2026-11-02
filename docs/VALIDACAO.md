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
| Boia real em posições de demanda/cheio | Modelo conhecido, sem teste integrado registrado | Continuidade e ensaio de entrada |
| FS300A real e adaptação elétrica | Circuitos propostos, sem leituras reais registradas | Medir níveis, pulsos e ramal |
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
| Som final | Desabilitado | Retomar somente se necessário, com driver adequado |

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
