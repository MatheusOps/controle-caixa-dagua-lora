> Atualização 18/11/2026: boia e FS300A responderam no monitor; adaptador resistivo efetivamente usado e buzzer estão em [BUZZER_CASA.md](BUZZER_CASA.md).

> Status atualizado em 02/11/2026: montagem de baixa tensão. Ver [matriz de evidências](VALIDACAO.md); proposta elétrica não é ensaio concluído.

# Ligações de baixa tensão — proposta de bancada

Conferir as inscrições da placa real antes de soldar. Os números são GPIO, não posição física do conector. Somente alimentação isolada e baixa tensão nesta etapa; nenhum borne de potência deve estar energizado.

## Rádio idêntico nos três nós

| SY-SX1278 | ESP32-C3 |
|---|---|
| 3V3 | 3,3 V regulados |
| GND | GND local |
| SCK | GPIO4 |
| MISO | GPIO5 |
| MOSI | GPIO6 |
| NSS | GPIO7 |
| RST | GPIO10 |
| DIO0 | Não conectado: consulta contínua por software |

Não deduzir a ordem física pelo giro da foto; usar as inscrições 3V3/GND/SCK/MISO/MOSI/NSS/RST/DIO0. Não aplicar 5 V ao rádio. Antena adequada de 433 MHz conectada antes de transmitir. Fios SPI curtos, preferencialmente até cerca de 10 cm em bancada; distância maior exige verificar integridade de sinal.

Fonte isolada 5 V de boa qualidade por local. ESP alimentado por USB-C. Sensor e módulo de relé usam alimentação separada da capacidade do GPIO. Projetar 3,3 V para os picos do rádio; não presumir que o regulador da placa suporta rádio e periféricos. Se usar regulador separado, não unir duas saídas 3,3 V. Os GNDs dos circuitos não isolados no mesmo local são comuns; não existe fio GND entre locais unidos apenas por rádio.

Prever desacoplamento próximo ao rádio (100 nF e capacitor de reserva, valor a validar no projeto de alimentação), caixas protegidas de água/condensação, prensa-cabos e separação física dos cabos de motor. Não aplicar 5 V ou rede elétrica a nenhum GPIO.

## CASA

| Componente | Ligação |
|---|---|
| Chave fixa | Um terminal ao GPIO1, outro ao GND; fechado = AUTO |
| Botão momentâneo NA | Um terminal ao GPIO0, outro ao GND |
| LED 1 | GPIO20 → resistor 470 Ω → ânodo; cátodo → GND |
| LED 2 | GPIO21 → resistor 470 Ω → ânodo; cátodo → GND |
| Buzzer ativo LOW (0.5) | VCC → 3V3; GND → GND; I/O → GPIO3; driver já no módulo |

Firmware ativa pull-up nas entradas. Chave/botão não recebem 5 V. Para cabos longos, prever entrada protegida, filtragem e pull-up externo a 3,3 V. LEDs comuns indicadores, não sinaleiros 12/24 V. O alto-falante de bobina não é ligado diretamente ao GPIO; driver depende do tipo e impedância. Um buzzer ativo não oferece necessariamente controle da frequência com tone().

## CAIXA

### Boia

Usar exclusivamente como contato seco, desconectada de rede elétrica. Identificar COM/NA/NF com continuidade nas duas posições, seguindo a embalagem. Não assumir cores universais.

- COM → GND.
- Contato escolhido → GPIO0.
- Contato não utilizado → isolado individualmente.
- Ajustar `FLOAT_DEMAND_LOW`: true significa contato fechado/GPIO LOW pede água.

Não colocar tensão de rede em nenhum fio dessa boia usada pelo ESP. A marcação 25 A é capacidade de comutação, não alimentação obrigatória. Essa interface simples não supervisiona ruptura/curto do cabo; com uma entrada, alguns defeitos não são distinguíveis do nível normal. Testar repetibilidade dos contatos em baixa corrente; a classificação de potência não garante desempenho de contato em corrente muito baixa.

### FS300A

Etiqueta recebida: 3,5–24 VDC, 1–60 L/min. Alimentar a 5 V. Cores usuais são vermelho alimentação, preto GND, amarelo pulsos, mas confirmar o exemplar antes de energizar.

**O GPIO1 receberá somente um sinal adaptado para 3,3 V.** Antes de conectar, identificar se a saída é coletor aberto ou saída ativamente dirigida.

| Saída confirmada | Interface possível |
|---|---|
| Coletor aberto sem pull-up interno para 5 V | Pull-up externo (ex. 4,7–10 kΩ) a 3,3 V; confirmar forma de onda/corrente |
| Pulsos ativamente dirigidos a 5 V | Divisor: amarelo → 10 kΩ → GPIO1; GPIO1 → 15 kΩ → GND, aproximadamente 3,0 V para entrada de 5 V; validar níveis baixo/alto e subida |
| Circuito desconhecido | Medir com instrumento e/ou usar buffer de entrada compatível, antes de conectar ao ESP |

O divisor é condicional a sinal de 5 V; não serve para pulsos de 12/24 V. Saída de coletor aberto não deve ser tratada automaticamente como push-pull. Circuito de proteção de cabo/surtos e buffer podem ser necessários na instalação externa. Não instalar pull-up a 5 V diretamente no GPIO.

Derivação hidráulica: Tê com saída principal livre para a caixa e ramal reduzido passando pelo sensor, também despejando na caixa. Garantir fluxo no ramal dentro de 1–60 L/min e verificar drenagem/sifão depois da parada. Não usar pulsos do ramal para calcular litros da caixa. Respeitar seta e orientação do sensor. Não usar esse arranjo como substituto da proteção local contra bomba a seco.

## BOMBA

GPIO0 é reservado para o acionamento de um canal do módulo SRD-05VDC-SL-C, com bobinas de 5 V. O histórico posterior confirmou acionamento na bancada com JD-VCC/VCC separados e IN1 ativo-baixo. Isso não valida ainda o comando do contator ou a instalação definitiva.

### Interface revisada — módulo fotografado com JD-VCC/VCC

Esta proposta substitui a interface NPN sugerida inicialmente. RETIRAR o jumper JD-VCC/VCC antes de alimentar tensões diferentes. JD-VCC recebe 5 V, VCC recebe 3,3 V, GND comum, IN1 vai ao GPIO0 da BOMBA. IN2 pode ser mantido em VCC (3,3 V) para desabilitar o canal não usado. Recomendado resistor de 10 kΩ de IN1 para VCC para manter desligado durante boot.

O módulo é candidato ao uso com essa separação, não garantido pela foto. A fonte das bobinas precisa fornecer corrente suficiente. Nunca ligar VCC a 5 V nesta conexão direta do GPIO. Se o LED acender mas o relé não comutar firmemente, falta margem de acionamento na entrada e será necessário driver externo mantendo o GPIO protegido; não resolver recolocando o jumper ou aplicando 5 V ao GPIO.

IN1 LOW aciona, HIGH desliga: `RELAY_ACTIVE_HIGH=false`. Ambiente `bomba_bancada` habilita o pino para teste com bornes VAZIOS. Outros ambientes mantêm o pino no nível desligado. As entradas possuem optoacopladores e os canais possuem transistores e diodos; não retirar componentes do módulo para o buzzer. GND comum significa que não há isolamento galvânico completo entre as alimentações nessa montagem.

Todos os seis bornes de parafuso devem permanecer vazios no teste; não conectar motor, contator ou rede elétrica. O teste integrado é por LED e clique do próprio relé.

GPIO1 reservado ao retorno opcional do contator. `CONTACTOR_FEEDBACK=-1` por padrão. Se houver contato auxiliar livre apropriado, ligar como contato seco de baixa tensão e confirmar GPIO disponível. Se o contato faz parte de circuito de rede, usar isolamento adequado, não conexão direta. O retorno indica contator, não água/motor.

`LOCAL_OK=-1` por padrão. As proteções de motor, seco, curto e parada local devem atuar fisicamente sobre o circuito de comando independentemente do ESP. Um sinal isolado opcional permite avisar o firmware, mas não substitui essa interrupção física.

## Ainda precisa ser fechado

- Foto do verso da SuperMini/inscrições e capacidade do seu regulador.
- Validar alimentação, boot/reset/brownout e acionamento firme do relé na montagem definitiva; foto e teste de bancada já foram relatados.
- Tensão da bobina e placa do contator/bomba.
- Buzzer novo foi confirmado em 3,3 V com I/O baixo; falta confirmar o alarme com firmware 0.5. Alto-falante antigo de 17,4 Ω permanece fora do circuito.
- Comprimentos dos cabos, fontes e distâncias/obstáculos do rádio.
- Proteções locais já existentes e características da origem da água.

O quadro de potência e os dispositivos de proteção devem ser dimensionados e montados/validados por profissional qualificado com esses dados. Não há desenho de rede elétrica neste pacote.
