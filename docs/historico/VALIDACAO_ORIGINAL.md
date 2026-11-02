# Validação da entrega 0.1

Data: 08/10/2026.

## Compilação real para ESP32-C3

Os três ambientes foram compilados com PlatformIO Espressif32 6.9.0,
Arduino ESP32 2.0.17 e toolchain RISC-V 8.4.0.
Biblioteca Arduino-LoRa 0.8.0 incluída no projeto.
Alvo genérico `esp32-c3-devkitm-1`, 4 MB de flash, USB CDC ativado.

| Ambiente | Resultado | RAM estática | Flash do aplicativo |
|---|---|---:|---:|
| casa | Compilou | 14732 bytes | 276980 bytes |
| caixa | Compilou | 14732 bytes | 276734 bytes |
| bomba | Compilou | 14732 bytes | 276764 bytes |

## Testes nativos

- 57 verificações de política/protocolo passaram.
- Testes integrados do firmware CASA, CAIXA e BOMBA passaram.
- Autenticação HMAC verificada com implementação OpenSSL no teste nativo;
  alteração de dados foi rejeitada. O alvo usa mbedTLS do ESP32.
- Duplicatas, desafios antigos, sessão nova, expiração de autorização,
  perda de fluxo, limite manual, intervalo entre partidas e oscilação de boia testados.
- Mesmo comando manual após timeout não reativa nem renova a sessão.
- Timeout de transmissão não bloqueia indefinidamente o controle.
- AddressSanitizer e UndefinedBehaviorSanitizer passaram; LeakSanitizer
  desativado no teste por restrição do ambiente de execução.

## O que ainda não foi ensaiado

Não houve gravação em placa física, medição de sinal do FS300A, ensaio da
alimentação, teste de alcance/interferência, teste hidráulico, nem acionamento
de relé/contator/motor. Testes integrados usam periféricos simulados; não
comprovam comportamento elétrico ou hidráulico.

A saída física do relé está desabilitada, a chave do rádio está no valor de
bancada, os tempos são demonstrativos e o enchimento adicional é zero.
Esses parâmetros e as interfaces pendentes precisam ser fechados antes de uso real.

## Revisão 0.1.1 — 17/10/2026

Controle de áudio corrigido por transições. Testes de regressão confirmam ausência de noTone antes do primeiro tone, uma chamada por transição e ausência de chamadas repetidas em 1.000 iterações estáveis. Os testes nativos de política e integração dos três papéis passaram novamente. A compilação para ESP32-C3 descrita acima refere-se à versão original 0.1; esta correção foi verificada no compilador nativo com periféricos simulados e será compilada pelo PlatformIO ao executar Upload. Sem teste em placa física nesta revisão.

## Revisão 0.1.2

Mensagem residual reportada em hardware após a 0.1.1. Áudio agora desabilitado na configuração de bancada; implementação habilitável usa LEDC inicializado explicitamente uma única vez e não chama tone/noTone. Testes nativos das três funções passaram novamente, incluindo regressão com áudio desabilitado e habilitado simulado. Nenhum novo ensaio físico/compilação cruzada realizado nesta revisão.

## Revisão 0.2 — bancada do relé

Acrescentado ambiente explícito bomba_bancada, com saída ativa-baixa para módulo JD-VCC/VCC fotografado. Testes nativos passaram nos três papéis normais e no papel bomba com bancada habilitada, incluindo pino HIGH desligado e LOW apenas durante comando autorizado. Não houve novo ensaio físico ou compilação cruzada nesta revisão. Montagem em 3,3 V depende da margem real do optoacoplador; não é garantida só pela fotografia. Manual e automático mantêm seus limites de bancada.

## Revisão 0.3 — manual de 10 minutos

MANUAL_MAX_MS=600000 na configuração. Regressão nativa usa esse parâmetro real e confirma partida, funcionamento após o primeiro minuto com renovações de comunicação e corte no prazo de dez minutos, sem renovar a sessão. Política, integração dos três papéis e bancada de relé passaram. Não houve novo ensaio físico nem compilação cruzada desta revisão; o PlatformIO compilará no Upload.

## Revisão 0.4

Chave automática e botão manual trocados exclusivamente na CASA. Testes nativos de política e integração nos três papéis e bomba de bancada passaram novamente. Sem novo ensaio em hardware ou compilação cruzada nesta revisão. Regravar apenas CASA; compatível com BOMBA/CAIXA anteriores.
