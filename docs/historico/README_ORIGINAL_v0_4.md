> **ATUALIZAÇÃO 0.4:** regrave SOMENTE CASA para inverter os controles: chave automática GPIO1–GND; botão manual GPIO0–GND. Depois de gravar, desligue a alimentação e troque os fios. LEDs e LoRa não mudaram; manual de 10 minutos continua. BOMBA/CAIXA já em uso não precisam ser regravadas.



# Caixa d'água — três ESP32-C3 e LoRa

Versão 0.4, protótipo para bancada. Chave automática no GPIO1 e botão manual no GPIO0.

## O que está incluído

- Firmware CASA: chave fixa do automático, botão momentâneo, dois LEDs e alarme.
- Firmware CAIXA: boia de contato e sensor FS300A em derivação.
- Firmware BOMBA: comando temporizado, verificações e comunicação com os dois outros nós.
- Protocolo autenticado HMAC-SHA256, desafios de comunicação e comandos identificados.
- Testes nativos da política de controle e protocolo.
- Guia de ligações de baixa tensão e roteiro de comissionamento.

Os três firmwares compartilham código e são selecionados pelos ambientes `casa`, `caixa` e `bomba` no PlatformIO. Cada placa recebe somente o seu ambiente.

**Nos ambientes normais, a saída física do relé está DESABILITADA por padrão. O ambiente explícito `bomba_bancada` habilita o pino para testar o módulo com todos os bornes de parafuso VAZIOS, sem contator ou motor.** O firmware da bomba simula as decisões e informa o estado lógico pelo rádio/USB. O LED 1 da casa pode indicar esse comando simulado: isso NÃO demonstra movimento do motor.

## Comportamento combinado

| Controle | Ação |
|---|---|
| Chave fixa fechada para GND | Habilita automático após passagem pela posição desligada |
| Chave aberta | Desativa automático; aguarda eventual clique de emergência |
| Clique com automático desativado | Solicita sessão manual; outro clique cancela |
| Clique com automático ativado | Silencia o alarme; não força partida |
| Trocar a chave | Cancela a sessão manual e reavalia o modo |

O manual de emergência ignora boia, fluxo e ausência do ESP da caixa. Não ignora perda de comunicação casa–bomba, tempo máximo, falha de comando conhecida ou proteções locais. É uma operação supervisionada: sem os sensores, não existe detecção eletrônica confiável de cheio ou falta de água por esta versão.

Falha de atuador/proteção local não é rearmada pela chave ou botão: corrigir fisicamente, verificar o conjunto e reiniciar a BOMBA, que começa desligada. O automático exige nova habilitação na casa.

Uma placa CASA que reinicia com a chave ligada NÃO habilita automaticamente: passe a chave por OFF e depois ON. Ao reconhecer uma sessão nova da BOMBA, a casa também cancela a sessão anterior e exige nova habilitação. Um clique manual antes da primeira comunicação com a bomba não é aceito.

## LEDs e alarme

| Situação | LED 1 | LED 2 |
|---|---|---|
| Automático aguardando, sem falha | Apagado | Apagado |
| Habilitar automático | Duas piscadas de 100 ms | Eventual falha permanece |
| Comando de bombeamento confirmado e recente | Aceso | Eventual falha permanece |
| Comunicação com bomba desconhecida | Apagado | Código 1 |
| Falha de boia/fluxo | Conforme comando conhecido | Código 2 |
| Tempo máximo excedido | Apagado após confirmação | Código 3 |
| Falha local/contator | Conforme estado conhecido | Código 4 |

Os códigos usam 100 ms aceso e 300 ms apagado entre flashes, em janelas de 7 segundos. Se houver várias categorias de falha, as janelas alternam os códigos. Não há LED permanente indicando que o automático está apenas habilitado. Dois LEDs apagados também podem significar falta de energia.

O buzzer gera um bipe curto periódico em falha. Com a chave AUTO ligada, um toque silencia. No modo desligado/manual, o botão continua reservado a ligar/parar; não misturamos silenciamento e partida. Nesta versão, uma mudança no conjunto de falhas reativa o aviso. Um circuito de acionamento apropriado precisa ser confirmado antes de conectar o alto-falante.

## Ferramentas e instalação

1. Instale VS Code e a extensão PlatformIO IDE, ou PlatformIO Core.
2. Abra esta pasta, onde está `platformio.ini`.
3. Conecte a antena do rádio e faça as ligações do guia.
4. Compile: `pio run`.
5. Grave uma placa por vez: `pio run -e casa -t upload`, depois `caixa` e `bomba` nas respectivas placas.
6. Abra o monitor USB: `pio device monitor -b 115200`.

O perfil usa `esp32-c3-devkitm-1` como alvo genérico C3, USB CDC ativado, flash padrão desse perfil e pinagem explícita. Confirmar flash/USB da SuperMini real durante o primeiro upload. Se não entrar no gravador: segure BOOT, pressione e solte RESET, solte BOOT e tente novamente. Depois pressione RESET para executar.

Dependências fixadas: PlatformIO Espressif32 6.9.0 e Arduino-LoRa 0.8.0, incluída em `lib/LoRa` com licença MIT. A primeira compilação precisa de internet para instalar o framework e o compilador.

## Parâmetros em `include/config.h`

| Parâmetro | Valor inicial | Situação |
|---|---:|---|
| HEARTBEAT_MS | 60.000 ms | Pedido periódico casa e caixa |
| LEASE_MS | 75.000 ms | Provisório; validade de resposta autenticada |
| REPLY_WINDOW_MS | 4.000 ms | Janela do desafio atual |
| START_FLOW_MS | 30.000 ms | Demonstrativo; medir e respeitar a bomba |
| LOST_FLOW_MS | 5.000 ms | Demonstrativo; após atualização local de fluxo |
| MANUAL_MAX_MS | 600.000 ms (10 min) | Demonstrativo de bancada; não é garantia hidráulica |
| AUTO_MAX_MS | 3 h 15 min | Demonstrativo, baseado nas 3 h aproximadas informadas |
| EXTRA_FILL_MS | 0 | Sem enchimento adicional até medir reserva |
| MIN_OFF_MS | 60.000 ms | Demonstrativo; substituir pelo limite do fabricante |
| MIN_FLOW_PULSES | 2 por janela de 1 s | Ajustar ao ramal real |
| OUTPUT_ENABLED | false | Relé fica desenergizado |
| COMMISSIONING_VALIDATED | false | Impede habilitar saída sem revisão explícita |
| CONTACTOR_FEEDBACK / LOCAL_OK | -1 | Entradas opcionais ainda não instaladas |

Não altere os tempos isoladamente sem recalcular margens. A estimativa de 20.000 L em 3 h é cerca de 111 L/min, não uma vazão medida. O atraso adicional, a validade de comunicação e o escoamento residual precisam caber na reserva acima da boia, usando a vazão máxima medida e margem. Falta de fluxo junto à caixa não substitui proteção local contra bomba a seco.

## Autenticação

Por padrão a chave tem 32 bytes zero, APENAS para bancada com a saída desabilitada. Todos os nós precisam usar a mesma chave. Para gerar uma privada, antes de compilar as três placas:

`python3 tools/generate_key.py`

O script altera somente a chave de `include/config.h`. Não publique esse arquivo após personalizá-lo. Não existe criptografia do conteúdo: HMAC autentica, mas não esconde telemetria. Cada início da bomba cria uma sessão aleatória de 64 bits. Respostas precisam devolver o desafio atual, no prazo; duplicatas não renovam a autorização. Eventos urgentes atualizam dados e comandos, mas não renovam a autorização de comunicação.

Cada clique é traduzido em um comando explícito, com identificador, e repetido até confirmação ou limite de tentativas. O receptor não executa comandos antigos como novas partidas. Uma mesma solicitação manual não reinicia seu cronômetro em heartbeats posteriores.

## Organização

- `src/main.cpp`: rádio, IO, firmware de cada nó e agendamento.
- `include/policy.h`: decisão de partida/parada, independente do hardware.
- `include/protocol.h`: formato de mensagens e validade dos desafios.
- `include/config.h`: pinos, limites e chave.
- `docs/LIGACOES.md`: proposta de circuito de baixa tensão.
- `docs/TESTES.md`: testes antes de acionar potência.
- `tests/run.sh`: testes nativos com g++, OpenSSL de desenvolvimento e sanitizadores (Linux/WSL; no Ubuntu, pacotes `g++` e `libssl-dev`).

## Limites desta versão

Não é controlador de segurança certificado. Uma boia única não mede litros, percentuais ou todos os defeitos: travamento mecânico e certos curtos podem parecer estados normais. O sensor no ramal não prova vazão suficiente na tubulação principal, nem detecta vazamento completo do sistema. As entradas de proteção opcionais só informam o firmware; as proteções elétricas devem interromper o comando fisicamente mesmo com ESP travado. Relé/contator soldado precisa de outro meio independente de interrupção. Um watchdog de firmware não substitui esses circuitos.

O retorno opcional de contator indica sua posição, não comprova rotação do motor. Sem retorno, LED e telemetria significam COMANDO, não motor confirmado. O contato de retorno não pode levar a rede elétrica ao ESP.

A frequência de referência é 433 MHz, conforme a placa. A inscrição não comprova homologação, potência autorizada ou conformidade da emissão. Conferir o equipamento e sua operação nas exigências da Anatel antes da instalação definitiva.

## Referências técnicas

- [Espressif — GPIO do ESP32-C3](https://docs.espressif.com/projects/esp-idf/en/v5.4/esp32c3/api-reference/peripherals/gpio.html)
- [Semtech — SX1278](https://www.semtech.com/products/wireless-rf/lora-connect/sx1278)
- [Arduino-LoRa — API](https://github.com/sandeepmistry/arduino-LoRa/blob/0.8.0/API.md)
- [PlatformIO — perfil ESP32-C3](https://docs.platformio.org/en/latest/boards/espressif32/esp32-c3-devkitm-1.html)
- [Anatel — radiação restrita](https://www.gov.br/anatel/pt-br/regulado/radiofrequencia/radiacao-restrita)

## Correção de 17/10/2026

O controle de áudio agora chama tone/noTone apenas quando o estado do bipe muda. Evita noTone antes do primeiro tone e chamadas repetidas a cada passagem do loop, que causavam erros de LEDC no ESP da casa. Protocolo, pinagem e regras de controle não mudaram. Regravar somente o ambiente casa.

## Revisão 0.1.2 — áudio de bancada

SPEAKER_ENABLED=false em config.h: não há chamadas ao periférico de áudio durante os testes de rádio. Após identificar alto-falante e validar driver, o áudio pode ser habilitado. O driver foi trocado por PWM LEDC do core 2.x inicializado uma vez, com duty zero para silêncio; não utiliza mais tone/noTone. Os testes nativos verificam estado desabilitado, inicialização única e transições. Regravar somente CASA.

## Revisão 0.2

Adicionado ambiente bomba_bancada com acionamento ativo-baixo, separado da liberação de produção. Os outros ambientes continuam sem saída física. Atualizada proposta para módulo JD-VCC/VCC separado, sem transistor externo no relé. Testes nativos agora cobrem também nível desligado HIGH e acionamento LOW no ambiente de bancada. Comunicação e pinagem restante não mudaram; CASA/CAIXA não precisam de nova gravação por esta revisão. O som continua desabilitado.

## Revisão 0.3

Manual máximo de 10 minutos para bancada, ajustável em include/config.h; contado na BOMBA e não renovado por heartbeat. Acrescentada identificação da versão e limite no monitor de inicialização. A pinagem da CASA continua GPIO0 chave, GPIO1 botão, GPIO20 LED1 e GPIO21 LED2. Áudio desabilitado. O limite de produção ainda deve ser definido pela reserva da caixa, condições de abastecimento e supervisão; 10 minutos não garante segurança hidráulica.

## Revisão 0.4

Invertidos exclusivamente SWITCH=1 e BUTTON=0 do painel da CASA. Identificação de firmware atualizada. Guias de pinagem atualizados; demais pinagens e protocolo preservados. Testes nativos de política e integração passaram novamente.
