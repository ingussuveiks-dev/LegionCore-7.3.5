"""Verify native Highmountain spearfishing registration, credit and reward in the linked PE."""
from pathlib import Path
import re
import runpy
import struct
from capstone import CS_OP_IMM, CS_OP_MEM
from capstone.x86_const import X86_REG_RIP


previous = runpy.run_path(str(Path(__file__).with_name('verify_warswords_final_credit_release.py')))
native, instructions = previous['native'], previous['instructions']
linked_map = native['args'].release / 'worldserver.map'
table, = re.findall(r'(?m)^\s+\w+:\w+\s+\?\?_7scene_highmountain_spearfishing@@6B@\s+([0-9a-fA-F]{16})',
                    linked_map.read_text(errors='replace'))
table = int(table, 16)
registration = instructions('?AddSC_highmountain@@')
assert any(entry.address + entry.size + operand.mem.disp == table for entry in registration
           for operand in entry.operands if operand.type == CS_OP_MEM and operand.mem.base == X86_REG_RIP)

trigger = '?OnTrigger@scene_highmountain_spearfishing@@'
slots = struct.unpack_from('<8Q', native['binary'], native['offset'](table))
assert native['symbol'](trigger) in slots
targets = native['calls'](trigger)
for method in ('?GetQuestStatus@Player@@', '?FindQuestSlot@Player@@', '?CanRewardWorldQuest@Player@@', '?CastSpell@Unit@@'):
    assert any(native['resolve'](address) in targets for name, address in native['symbols'].items()
               if name.startswith(method)), method


def uses_constants(function, values):
    actual = {operand.imm for entry in instructions(function) for operand in entry.operands if operand.type == CS_OP_IMM}
    assert values <= actual, f'{function}: missing {values - actual}'


uses_constants(trigger, {1217, 1576, 41253, 7732, 205401, 205405})
receipt = native['symbol']('?UsesWorldQuestRotationReceipt@@')
assert receipt in native['calls']('?CanRewardWorldQuest@Player@@')
end = min(address for address in native['symbols'].values() if address > receipt)
assert end - receipt <= 64
start = native['offset'](receipt)
assert any(entry.mnemonic == 'cmp' and any(operand.type == CS_OP_IMM and operand.imm == 41253 for operand in entry.operands)
           for entry in previous['decoder'].disasm(native['binary'][start:start + end - receipt], receipt))
uses_constants('?CalculateWorldQuestReward@QuestDataStoreMgr@@', {41253, 41278, 124109})
print('PASS linked Highmountain scene registration, scoped native credit, rotation gate and salmon rewards.')
