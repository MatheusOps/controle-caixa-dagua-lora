# Hardware e configuração

## Componentes conhecidos

| Item | Quantidade | Identificação / situação |
|---|---:|---|
| ESP32-C3 SuperMini USB-C | 3 | Identificados pelas fotos/histórico; capacidade do regulador sob carga ainda não medida |
| Rádio | 3 | SY-SX1278 433 MHz V4.0; antena adequada em cada unidade |
| Boia | 1 | Fertak 1625, contato de três fios; usar em baixa tensão |
| Fluxo | 1 | FS300A G3/4; etiqueta relatada 3,5–24 V, 1–60 L/min; em ramal |
| Relé | 1 módulo | Dois canais SRD-05VDC-SL-C, bobinas 5 V, JD-VCC/VCC separados |
| Chave fixa e botão NA | 1 cada | Contatos ao GND da CASA |
| LEDs indicadores | 2 | Mesma cor; resistores próprios de 470 Ω a 1 kΩ |
| Fontes locais | A definir | 5 V; validar capacidade, isolamento e quedas |
| Buzzer | 1 módulo | Três pinos VCC/I/O/GND, ativo LOW confirmado em 3,3 V; antigo alto-falante de 17,4 Ω excluído |
| Contator e proteções | A definir/confirmar | Dados do motor e bobina ainda pendentes |

Não deduzir pinagem de transistor J3Y nem cores de boia/sensor sem conferir o exemplar. Ligações detalhadas: [LIGACOES.md](LIGACOES.md) e [MONTAGEM_INTEGRADA.md](MONTAGEM_INTEGRADA.md).

## Relé confirmado na bancada

Jumper JD-VCC/VCC retirado. JD-VCC=5 V; VCC=3,3 V; GND comum; IN1=GPIO0 da BOMBA. IN1 HIGH desliga e LOW liga. IN2 mantido em VCC de 3,3 V por ponte local para manter canal 2 desligado. Pull-up de 10 kΩ em IN1 recomendado para reset; sua instalação/medição não foi confirmada no histórico.

Se ESP usa USB do PC e relé usa fonte externa, não unir os positivos de 5 V; unir GND conforme circuito. Se usa fonte única de 5 V, evitar retorno para USB. Uma confirmação de clique não valida brownout, temperatura, ruído, corrente da fonte ou comando do contator.

## Parâmetros atuais 0.5

| Parâmetro | Valor | Situação |
|---|---:|---|
| HEARTBEAT_MS / LEASE_MS | 60.000 / 75.000 ms | Enlace de bancada funcionou; pior caso em campo pendente |
| REPLY_WINDOW_MS / STATUS_MS | 4.000 / 5.000 ms | Configuração de protocolo |
| DEBOUNCE_MS / FLOAT_STABLE_MS | 50 / 2.000 ms | Filtro de botão / boia |
| FLOW_WINDOW_MS / MIN_FLOW_PULSES | 1.000 ms / 2 pulsos | Ajustar ao ramal real |
| START_FLOW_MS / LOST_FLOW_MS | 120.000 / 30.000 ms | Até 2 min para fluxo inicial / 30 s sem fluxo depois; validar com água |
| MANUAL_MAX_MS | 600.000 ms | Simulado; teste físico completo de 10 min pendente |
| AUTO_MAX_MS | 14.400.000 ms = 4 h | Solicitado pelo usuário; teste hidráulico pendente |
| EXTRA_FILL_MS | 0 | Sem atraso adicional |
| MIN_OFF_MS / FEEDBACK_MS | 0 / 1.500 ms | Sem espera entre partidas / retorno opcional |
| OUTPUT_ENABLED / COMMISSIONING_VALIDATED | false / false | Produção desabilitada |
| RELAY_BENCH_ENABLED | Condicional à compilação | true somente em `bomba_bancada` |
| SPEAKER_ENABLED / SPEAKER_ACTIVE_LOW | true na CASA / true | Buzzer ativo: LOW liga e HIGH desliga |
| CONTACTOR_FEEDBACK / LOCAL_OK | -1 / -1 | Entradas não configuradas |
| FLOAT_DEMAND_LOW | true | GPIO0 fechado ao GND solicita água; conferir montagem da boia |
| KEY | 32 bytes zero | Pública, apenas bancada |

`PumpPolicy::Limits` tem padrão de manual de 60 s para testes/uso independente. No firmware, `setup()` substitui os limites pelos valores de `cfg`, incluindo 600 s; não confundir o padrão da estrutura com o valor efetivamente utilizado pelo firmware da BOMBA.

Reserva hidráulica deve cobrir vazão máxima × (enchimento adicional + atraso por comunicação + parada/escoamento), mais margem. Capacidade total da caixa não é reserva acima da boia. Não habilitar atraso com base apenas nas 3 h estimadas.

Antenas do kit ainda precisam de proteção contra água/condensação e ensaio de alcance com caixa fechada no local definitivo. Não há validação ambiental, de emissão/homologação ou de imunidade a surtos nesta entrega.
