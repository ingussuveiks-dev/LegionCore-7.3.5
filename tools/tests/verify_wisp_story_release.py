"""Verify Wisp in the Willows vehicle, spell, hazard and return callbacks in the linked PE."""
from pathlib import Path
import re
import runpy
import struct
from capstone import CS_OP_MEM
from capstone.x86_const import X86_REG_RIP


previous = runpy.run_path(str(Path(__file__).with_name('verify_warswords_final_credit_release.py')))
native, instructions = previous['native'], previous['instructions']
linked_map = (native['args'].release / 'worldserver.map').read_text(errors='replace')


def references(function):
    return {ins.address + ins.size + op.mem.disp for ins in instructions(function) for op in ins.operands
            if op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP}


def vtable(name):
    address, = re.findall(r'(?m)^\s+\w+:\w+\s+' + re.escape('??_7' + name + '@@6B@') +
                          r'\s+([0-9a-fA-F]{16})', linked_map)
    return int(address, 16)


def has_slot(address, function, count):
    entries = struct.unpack_from(f'<{count}Q', native['binary'], native['offset'](address))
    assert native['symbol'](function) in entries, function


registered = references('?AddSC_valsharah_quest_support@@')
for script, handler, length in (('vehicle_valsharah_bonded_wisp', 'OnAddPassenger', 12),
                                ('player_valsharah_wisp_ride', 'OnBeforeLogout', 48)):
    address = vtable(script)
    assert address in registered, script
    has_slot(address, f'?{handler}@{script}@@', length)

factory = '?$GenericAreaTriggerEntityScript@Uat_valsharah_wisp_grouper@@'
assert vtable(factory) in registered
has_slot(vtable(factory), f'?GetAI@{factory}@@', 8)
grouper = vtable('at_valsharah_wisp_grouper')
assert grouper in references(f'?GetAI@{factory}@@')
has_slot(grouper, '?OnUnitEnter@at_valsharah_wisp_grouper@@', 16)

edges = {
    '?OnAddPassenger@vehicle_valsharah_bonded_wisp@@': ('?Credit@WispInTheWillows@@', '?MoveSmoothFlyPath@MotionMaster@@'),
    '?SummonRide@spell_valsharah_wisp_bond@@': ('?GetOriginalTarget@SpellScript@@', '?SummonCreature@Map@@',
        '?BindQuestObject@Player@@', '?EnterVehicle@Unit@@'),
    '?GrowSeed@spell_valsharah_wisp_grow_tree@@': ('?GetHitCreature@SpellScript@@', '?Credit@WispInTheWillows@@',
        '?ReturnToSyndrelle@WispInTheWillows@@'),
    '?Credit@WispInTheWillows@@': ('?SetQuestObjectiveData@Player@@', '?CanCompleteQuest@Player@@', '?CompleteQuest@Player@@'),
    '?OnUnitEnter@at_valsharah_wisp_grouper@@': ('?NearTeleportTo@Unit@@',),
    '?OnBeforeLogout@player_valsharah_wisp_ride@@': ('?ExitVehicle@Unit@@', '?RemoveAurasDueToSpell@Unit@@'),
}
for source, targets in edges.items():
    actual = native['calls'](source)
    for target in targets:
        assert any(native['resolve'](address) in actual for name, address in native['symbols'].items()
                   if name.startswith(target)), f'Missing linked call {source} -> {target}'

print('PASS linked Wisp bonding, controlling seat, persistent seed credit, grouper recovery and exit callbacks.')
