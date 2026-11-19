# Segurança, chaves e limites operacionais

## Segredo de autenticação

O ZIP contém `constexpr uint8_t KEY[32]={0};` em `include/config.h`: chave pública de bancada. A verificação HMAC funciona, mas qualquer pessoa que conheça a chave pode produzir mensagens válidas.

`python3 tools/generate_key.py` substitui a chave por 32 bytes aleatórios no próprio `config.h`, sem imprimi-la. **Esse arquivo é rastreado pelo Git**; colocá-lo no `.gitignore` não impediria enviar suas mudanças. Para gravar uma instalação, use uma cópia local separada, gere a chave nessa cópia e compile os três nós com o mesmo segredo. Não envie a cópia nem firmware com segredo embutido ao repositório.

Evolução pendente: segredo em arquivo local ignorado, exemplo público e verificação antes de commit. Não foi alterado o firmware nesta organização.

HMAC-SHA256 usa tag truncada de 16 bytes, sem criptografia da telemetria. Há sessão, sequência, desafio e janela de resposta; testes selecionados não equivalem a auditoria criptográfica. Sync word não é segredo. Não há identificador de instalação separado no quadro atual; instalações independentes precisam de chaves distintas e planejamento do rádio.

## Operação

- Produção não liberada: `OUTPUT_ENABLED=false`, `COMMISSIONING_VALIDATED=false`.
- `bomba_bancada` é uma exceção para relé vazio, não autorização de motor.
- `CONTACTOR_FEEDBACK=-1`, `LOCAL_OK=-1`: entradas opcionais não configuradas.
- Falta de fluxo na caixa não substitui proteção contra funcionamento a seco junto da bomba.
- Manual ignora sensores e pode transbordar ou operar sem água. Dez minutos é teto configurado, não garantia hidráulica.
- Relé/contator soldado exige meio físico independente de interrupção.
- Na 0.5, som ativo somente na CASA com módulo buzzer de três pinos, VCC em 3V3 e entrada I/O em GPIO3, ativo LOW. O alto-falante antigo de 17,4 Ω continua excluído.

Problemas conhecidos: [PENDENCIAS.md](docs/PENDENCIAS.md). Não incluir credenciais em issues, logs ou capturas.
