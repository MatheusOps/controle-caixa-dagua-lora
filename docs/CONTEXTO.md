# Contexto e decisões

Fontes: conversa “Planejamento sistema bombeamento”, [link compartilhado](https://chatgpt.com/share/6ad7e7db-c2d0-83e9-9488-0c7f7ad1768b), percorrida do primeiro pedido de 08/10/2026 à última pendência de troca de modo; e `Projeto_Caixa_Dagua_ESP32C3_v0_4.zip`, recebido em 02/11/2026. Relatos não equivalem a medições reproduzidas nesta revisão.

## Instalação pretendida

Área rural, caixa de 20.000 L e enchimento estimado em 3 h. A conta de 111 L/min é estimativa, não medição. Três ESP32-C3 SuperMini com alimentação local de 5 V e rádios SX1278 de 433 MHz. Dados elétricos completos de bomba/contator ainda pendentes.

O usuário escolheu manter uma boia simples, sem comprar sensores de múltiplos níveis. Pediu enchimento adicional após indicar cheio; o parâmetro existe, mas está zero até medir reserva, vazão e atrasos. FS300A em ramal reduzido e saída principal livre, ambos para a caixa: é preciso garantir fluxo no ramal, sem inferir volume total pelos pulsos.

## Decisões finais

1. Dois controles físicos: chave fixa do automático e botão momentâneo manual. Não é controle único e não exige segurar por 3 s.
2. Chave aberta desativa automático, mas permite manual deliberado pelo botão: um clique solicita, outro cancela.
3. Manual ignora boia, fluxo e indisponibilidade da CAIXA; mantém CASA–BOMBA, prazo e proteções locais. Existe divergência no código para reinício da CAIXA: ver pendências.
4. Trocar chave cancela manual e pedido pendente; voltar não recupera sessão anterior.
5. Dois LEDs da mesma cor, identificados por posição. A proposta de flashes periódicos no manual foi substituída: LED 1 aceso com comando confirmado, duas piscadas ao habilitar AUTO e apagado na espera; LED 2 indica falhas.
6. Na 0.4, chave=GPIO1 e botão=GPIO0. Pinagem inversa em documentos antigos é histórica.
7. Som adiado. Alto-falante mediu 17,4 Ω, sugerindo bobina. Discussão de J3Y, resistores e diodo não resultou em montagem validada; áudio desabilitado.
8. Manual inicial=60 s, depois=600 s; intervalo entre partidas=60 s. Reduzir intervalo para 5 s foi sugestão, não mudança aplicada ao ZIP.
9. Preferência do usuário: testes integrados, sem repetir os já aprovados, salvo regressão, mudança relevante ou investigação de falha.

## Ponto de continuidade

Após gravar `bomba_bancada`, usuário confirmou o relé (“agora sim, 100%”). Depois relatou dificuldade no primeiro clique manual após ligar/desligar automático. Última orientação: observar `manual=1 bomba=0` durante espera e não clicar de novo, pois cancela. Não há conclusão posterior.

Portas históricas: CASA COM6, CAIXA COM7, BOMBA COM3; podem mudar. Anexos fotográficos e versões antigas citados na conversa não foram incluídos automaticamente. Não foram inventados esquema de potência, laudos ou medições.

## Continuidade — 18/11/2026

Boia e FS300A responderam no monitor (teste por sopro); retorno da boia confirmado. Adaptador com 1 kΩ de +5 V ao amarelo, divisor 5 kΩ/10 kΩ e sinal medido em 3,17 V. Usuário comprou módulo buzzer de três pinos, confirmou som com I/O no GND em alimentação 3,3 V e informou tudo conectado. Firmware 0.5 habilita o buzzer ativo LOW na CASA. Isso substitui a decisão antiga de adiar o som; o alto-falante de 17,4 Ω permanece excluído. Integração com o firmware 0.5 ainda aguarda confirmação física.

Atualização 0.5.3: usuário pediu partida automática sem espera e mais tolerância de fluxo. Aplicado MIN_OFF_MS=0, START_FLOW_MS=120000 e LOST_FLOW_MS=30000; filtro de boia 2 s preservado. Prazos ainda não validados com água.
