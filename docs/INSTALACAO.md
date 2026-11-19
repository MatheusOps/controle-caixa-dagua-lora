> Para atualizar o buzzer, [regrave apenas CASA com a versão 0.5](BUZZER_CASA.md). CAIXA/BOMBA não precisam de nova gravação.

# Instalação, gravação e diagnóstico

## Ferramentas

VS Code com PlatformIO IDE, ou PlatformIO Core. Plataforma fixada em `espressif32@6.9.0`, framework Arduino; dependência Arduino-LoRa 0.8.0 incluída. Alvo genérico `esp32-c3-devkitm-1`, USB CDC ativado. Confirmar comportamento da SuperMini real.

Abra a raiz do repositório, não apenas `src/main.cpp`. Primeira compilação precisa baixar ferramentas/framework. No VS Code: Ctrl+Shift+P → PlatformIO: New Terminal.

```bash
pio run
pio run -e bomba_bancada
```

Esses comandos compilam; não fazem flash. Neste preparo, a compilação cruzada não foi reexecutada; ver [VALIDACAO.md](VALIDACAO.md).

## Uma placa, um ambiente

| Placa | Ambiente | ID | Porta histórica |
|---|---|---:|---|
| CASA | casa | 1 | COM6 |
| CAIXA | caixa | 2 | COM7 |
| BOMBA sem saída | bomba | 3 | COM3 |
| BOMBA com relé vazio | bomba_bancada | 3 | COM3 |

```bash
pio device list
pio run -e casa -t upload --upload-port COM6
pio run -e caixa -t upload --upload-port COM7
pio run -e bomba_bancada -t upload --upload-port COM3
```

Execute apenas o comando da placa conectada. Evite `pio run -t upload`: os ambientes padrão são três e a última gravação substitui as anteriores na mesma placa. Portas variam no Windows; Linux usa nomes diferentes.

Mantenha monitor fechado antes do upload (Ctrl+C). Se travar em Connecting: segure BOOT, pressione/solte RESET, solte BOOT e tente upload. A porta pode mudar. Depois RESET sem BOOT executa o programa.

## Monitor serial

```bash
pio device monitor -p COM6 -b 115200
```

Troque porta conforme a placa. Inicialização informa ID, rádio, saída física, tipo de chave, firmware e limite manual. BOMBA de bancada acrescenta `RELE_BANCADA=HABILITADO - BORNES VAZIOS, SEM CONTATOR/MOTOR`.

| Linha | Placa / interpretação |
|---|---|
| `auto=... manual=... bombaConhecida=... bomba=... falhas=...` | CASA |
| `boiaBaixa=... fluxo=... pulsosRamal=...` | CAIXA |
| `estado=... comando=... falhas=... casa=... caixa=...` | BOMBA |

`radio=OK` só prova inicialização local. Na BOMBA, `casa=1 caixa=1` demonstra respostas recentes; ao desligar um nó, 1 persiste até vencer a última validade de 75 s. Logs aparecem a cada 5 s.

## Operação da CASA 0.5

Chave GPIO1–GND, botão GPIO0–GND. Com chave aberta e BOMBA reconhecida, clique solicita manual; outro cancela. Aguarde intervalo mínimo desde a última parada. Para automático, passe por aberto e depois fechado após comunicação; chave já fechada no boot não habilita sozinha.

Na 0.5.3 não há intervalo mínimo entre partidas. Se aparecer `manual=1 bomba=0`, conferir comunicação, confirmação e proteções; segundo clique cancela. Se `manual=0` persistir após um único clique ao trocar de modo, preserve os logs: há uma pendência aberta, não trate tudo como espera normal.

## Diagnóstico rápido

| Sintoma | Conferir |
|---|---|
| Sem porta | Cabo de dados, USB, BOOT/RESET e gerenciador de dispositivos |
| Porta ocupada | Fechar monitor/outro programa |
| `radio=FALHA` | Antena, 3,3 V, SPI, GND e pinagem |
| Rádio OK, sem pares | Três papéis corretos, mesma configuração/chave, alimentação e enlace |
| `comando=1`, relé sem clique | Ambiente `bomba_bancada`, confirmação no boot, 5 V JD-VCC, 3,3 V VCC, IN1 e GND |
| IN1 sempre 3,3 V | Verificar ambiente gravado e fio até GPIO0 da BOMBA |
| Reinício / USB perde conexão | Medir fonte, cabos e consumo; reconexão serial sozinha não prova travamento |
| Erro de LEDC | Na 0.5 o buzzer usa saída digital, sem LEDC; não conectar alto-falante antigo ao GPIO |

Não alterar polaridade ou aplicar 5 V no GPIO por tentativa. Testes existentes são de bancada com bornes do relé vazios.
