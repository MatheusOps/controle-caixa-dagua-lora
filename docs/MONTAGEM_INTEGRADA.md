> Atualização 18/11/2026: leitura de boia/FS300A já confirmada; não repetir a montagem antiga com transistor para o sensor se o adaptador resistivo já validado está instalado. Ver [registro atual](BUZZER_CASA.md).

> O acionamento manual do relé foi confirmado posteriormente pelo usuário. Sensores integrados, LEDs externos e motor continuam sem aprovação registrada; ver [VALIDACAO.md](VALIDACAO.md).

# Montagem integrada de bancada — 0.5

Montar com fontes desligadas. Motor, contator e rede elétrica não entram nesta bancada. Alto-falante antigo excluído; buzzer novo ativo LOW em 3,3 V, GPIO3, habilitado na CASA 0.5. Manter os três rádios e antenas como já validados.

## BOMBA — relé de dois canais fotografado

1. Retirar o jumper que une JD-VCC e VCC.
2. Todos os seis bornes de parafuso ficam VAZIOS.
3. Usar somente canal 1.

| Pino do módulo | Conexão |
|---|---|
| JD-VCC | +5 V da fonte de baixa tensão |
| VCC | 3V3 do ESP da BOMBA |
| GND | GND da fonte e do ESP |
| IN1 | GPIO0 da BOMBA |
| IN2 | VCC de 3,3 V, para manter canal 2 desligado |
| Entre IN1 e VCC | Resistor 10 kΩ recomendado para manter desligado no reset |

Há dois pontos VCC e mais de um GND na placa; usar as inscrições. Não confundir VCC com JD-VCC. Não conectar saídas de duas fontes em paralelo. Se ESP estiver no USB do PC e a bobina em fonte 5 V externa, unir somente GND e os sinais descritos; não unir os dois +5 V. Se tudo for alimentado por uma única fonte 5 V, respeitar o circuito de entrada da placa e evitar retorno de alimentação para o USB do computador.

**Limitação:** módulos semelhantes nem sempre acionam firmemente com VCC de 3,3 V. Se só acender LED ou houver vibração/comutação instável, parar o teste e usar interface de transistor em 5 V; nunca aplicar 5 V ao GPIO. O usuário depois confirmou funcionamento desse módulo na bancada; não há ensaio físico independente nesta revisão nem liberação de potência. O guia HandsOn (https://www.handsontec.com/dataspecs/2Ch-relay.pdf) descreve essa separação e essa limitação.

Regravar somente BOMBA usando o projeto atualizado:

`pio run -e bomba_bancada -t upload`

O monitor deve mostrar `RELE_BANCADA=HABILITADO`. A saída ativa em LOW; no boot deve permanecer HIGH/desligada. A flag de liberação de produção OUTPUT_ENABLED continua falsa; isso não bloqueia o ambiente explícito de bancada. Só usar com bornes vazios.

## CASA — chave, botão e dois LEDs

| Componente | Conexão |
|---|---|
| Chave fixa | GPIO1 e GND; fechada habilita AUTO |
| Botão momentâneo NA | GPIO0 e GND; clicar e soltar liga/cancela manual com AUTO desligado |
| LED 1 | GPIO20 → resistor 470 Ω a 1 kΩ → ânodo LED; cátodo → GND |
| LED 2 | GPIO21 → resistor 470 Ω a 1 kΩ → ânodo LED; cátodo → GND |

Depois de reconhecer a bomba, passar a chave por OFF e ON para habilitar automático. LED 1 aceso indica comando recente, não prova motor girando. LED 2 mantém os códigos de falha. Som ativo na CASA 0.5; ver BUZZER_CASA.md.

## CAIXA — boia

Boia totalmente desconectada de qualquer rede elétrica. Identificar COM e contatos com continuidade nas duas posições. COM → GND; contato escolhido → GPIO0; terceiro fio isolado. Configuração atual: contato fechado pede água; contato aberto encerra. Confirmar isso movimentando a boia na montagem integrada. Uma boia de cabo com contrapeso pode ter diferencial mecânico; não adicionar atraso sem medir a reserva.

## CAIXA — sensor FS300A

Alimentar sensor em 5 V, respeitando a etiqueta 3,5–24 V. Vermelho costuma ser alimentação, preto GND e amarelo pulsos: confirmar no próprio conjunto antes de ligar. Nunca conectar sinal de 5 V diretamente ao GPIO.

Para não depender de saída push-pull versus coletor aberto, uma opção é usar o J3Y/S8050 retirado e aprovado no teste básico, com três resistores de 10 kΩ:

| Elemento | Conexão |
|---|---|
| Alimentação sensor | +5 V e GND comum à CAIXA |
| Sinal do sensor | Resistor 10 kΩ até BASE do J3Y |
| EMISSOR do J3Y | GND |
| COLETOR do J3Y | GPIO1 da CAIXA |
| Pull-up de saída | Resistor 10 kΩ entre GPIO1 e 3V3 |
| Pull-up do sinal | Resistor 10 kΩ entre sinal do sensor e +5 V |

A saída deve permitir o pequeno carregamento desses resistores. Identificar BASE/COLETOR/EMISSOR pelo datasheet e medição; não adivinhar a orientação dos terminais. J3Y é código comum de S8050 mas não substitui conferir o fabricante/pinagem e testar a peça doadora. Se a peça não foi identificada/aprovada, deixar o sensor sem conexão ao GPIO até concluir a interface. Esse circuito usa a bobina de NENHUM alto-falante e não precisa do diodo de proteção do alto-falante.

A saída do adaptador é invertida, mas a contagem de pulsos continua válida porque a frequência não muda. O adaptador destina-se a sinal alimentado em 5 V; não usar esta proposta para saída industrial de tensão desconhecida. Verificar o sinal na montagem e confirmar pulsos no monitor. A contagem é do ramal e não dos litros totais da caixa.

Instalar FS300A no ramal com fluxo dentro da faixa indicada de 1–60 L/min. Tanto ramal quanto saída principal despejam na caixa. Não deixar saída principal livre sem garantir que água realmente passe pelo ramal; observar drenagem após parada.

## Um teste integrado

1. Alimentar os três nós com a chave AUTO desligada. Aguardar reconhecimento de casa e caixa.
2. Com todos os bornes do relé vazios, dar um clique manual: LED 1 da casa, LED IN1 do módulo e clique mecânico devem acompanhar comando=1. Outro clique desliga. Na 0.5.3 não há espera mínima entre partidas.
3. Para AUTO: boia na posição de demanda e fluxo disponível no sensor quando a partida for simulada. A chave precisa passar por OFF->ON com comunicação válida. O firmware só vê fluxo quando água realmente gira o sensor.
4. Levar boia à posição de cheio: comando e relé desligam (enchimento adicional zero).
5. Se não houver água circulando pelo sensor na bancada, uma partida AUTO termina por falta de fluxo após o prazo inicial de 120 s (0.5.3), ainda sem calibração hidráulica. Isso é esperado, não contornar para produção.
6. A sessão manual permite confirmar o relé sem depender de água, boia ou ESP da caixa. Continua limitada a 10 min e depende da casa.

Os testes de rádio, botão e tempo já realizados não precisam ser repetidos separadamente para iniciar esta bancada. A integração do relé e dos sinais elétricos precisa ser confirmada antes de potência. Esta versão NÃO libera uso com motor: faltam dados do contator, proteções locais e validação dos tempos hidráulicos.
