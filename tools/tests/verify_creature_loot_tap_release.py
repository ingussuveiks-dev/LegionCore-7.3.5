"""Verify the linked controlled-attacker branch and the existing owner resolver."""

from pathlib import Path
import re
import runpy
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_64


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
binary = native['binary']
mapping = (native['args'].release / 'worldserver.map').read_text(errors='replace')
stamp = re.search(r'Timestamp is ([0-9A-Fa-f]+)', mapping)
assert stamp and int(stamp[1], 16) == struct.unpack_from('<I', binary, native['pe'] + 8)[0]
assert re.search(r'SetLootRecipient@Creature\S*\s+[0-9A-Fa-f]{16}\s+f\s+game:Creature\.obj', mapping)

entry = '?SetLootRecipient@Creature@@'
owner = native['symbol']('?GetCharmerOrOwnerPlayerOrPlayerItself@Unit@@')
address = native['symbol'](entry)
begin = native['offset'](address)
instructions = list(Cs(CS_ARCH_X86, CS_MODE_64).disasm(binary[begin:begin + 170], address))
owner_call = next(i for i, op in enumerate(instructions)
                  if op.mnemonic == 'call' and native['resolve'](int(op.op_str, 16)) == owner)
players, vehicle, controlled = [i for i, op in enumerate(instructions[:owner_call])
                                if op.mnemonic in ('cmp', 'test') and 'byte ptr [rdx + ' in op.op_str]
assert instructions[players + 1].mnemonic == 'je'
assert instructions[vehicle + 1].mnemonic == 'jne'
assert instructions[players + 1].op_str == instructions[vehicle + 1].op_str
assert int(instructions[players + 1].op_str, 16) == instructions[controlled + 2].address
assert instructions[controlled].mnemonic == 'cmp' and instructions[controlled].op_str.endswith(', 0')
assert instructions[controlled + 1].mnemonic == 'je' and int(instructions[controlled + 1].op_str, 16) > instructions[owner_call].address
assert native['symbol'](entry) in native['calls']('?DealDamage@Unit@@')
print('PASS linked damage dispatch admits controlled attackers before resolving the same player loot tap')
