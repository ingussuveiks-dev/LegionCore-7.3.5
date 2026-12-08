"""Verify the linked Al'Abas registration, native talk and personal visit hooks."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
register = '?AddSC_alabas_lamp@@'
assert native['symbol'](register) in native['calls']('?AddLegionScripts@@'), 'Legion loader omits the AlAbas scripts'
assert b'npc_alabas_lamp_genie\x00' in native['binary'], 'Native AlAbas actor registration is absent'

edges = {
    '?OnUpdate@LampVisit@AlabasLamp@@': ('?SummonCreature@Map@@', '?MoveFollow@MotionMaster@@'),
    '?OnGossipHello@GenieGossip@AlabasLamp@@': ('?TalkedToCreature@Player@@', '?IsWithinLOSInMap@WorldObject@@'),
    '?OnBeforeLogout@LampVisit@AlabasLamp@@': ('?DespawnOrUnsummon@Creature@@',),
}
for source, targets in edges.items():
    actual = native['calls'](source)
    for target in targets:
        assert any(native['resolve'](address) in actual for name, address in native['symbols'].items()
                   if name.startswith(target)), f'Missing linked AlAbas action {source} -> {target}'

print('PASS linked AlAbas registration, owned summon, native talk credit and logout cleanup.')
