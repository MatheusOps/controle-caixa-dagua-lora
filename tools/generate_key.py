#!/usr/bin/env python3
"""Gera a mesma chave para compilar os três ambientes; não imprime o segredo."""
from pathlib import Path
import re
import secrets

config = Path(__file__).resolve().parents[1] / 'include' / 'config.h'
source = config.read_text()
key = ','.join(f'0x{x:02x}' for x in secrets.token_bytes(32))
updated, count = re.subn(r'constexpr uint8_t KEY\[32\]=\{[^}]*\};',
                         'constexpr uint8_t KEY[32]={' + key + '};', source)
if count != 1:
    raise SystemExit('Não foi possível localizar a chave; nenhum arquivo foi alterado.')
config.write_text(updated)
print('Chave privada configurada. Recompile os três ambientes e não publique config.h.')
