"""Verify the scoped Deathwarder tracking call in the linked kill-reward code."""

from pathlib import Path
import bisect
import runpy

from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
reward = '?_RewardKillCredit@KillRewarder@@AEAAXPEAVPlayer@@@Z'
callback = '??R<lambda_1>@?6??_RewardKillCredit@KillRewarder@@AEAAXPEAVPlayer@@@Z@QEBAXXZ'
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True


def immediates(name):
    address = native['symbol'](name)
    rva = address - native['base']
    index = bisect.bisect_right(native['starts'], rva) - 1
    begin, end, unwind = native['functions'][index]
    assert begin <= rva < end, name
    origin = native['root'](begin, unwind)
    for following, stop, info in native['functions'][index + 1:]:
        if following != end or native['root'](following, info) != origin:
            break
        end = stop
    offset = native['offset'](address)
    body = native['binary'][offset:offset + end - rva]
    return {operand.imm for instruction in decoder.disasm(body, address)
            for operand in instruction.operands if operand.type == CS_OP_IMM}


assert {125951, 1220, 25310150, 48381} <= immediates(reward)
assert 48381 in immediates(callback)
assert native['symbol']('?CompleteQuest@Player@@QEAAXI@Z') in native['calls'](callback)
print('PASS linked Highmountain spawn, hidden quest bit dispatch and real native completion call.')
