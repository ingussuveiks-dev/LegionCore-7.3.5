"""Verify the linked Paladin flight, private actors and ritual receipts."""
from pathlib import Path
import re
import runpy


previous = runpy.run_path(str(Path(__file__).with_name('verify_warswords_final_credit_release.py')))
native = previous['native']
linked_map = (native['args'].release / 'worldserver.map').read_text(errors='replace')

handlers = (
    '?AddSC_class_hall_artifact_onboarding@@',
    '?GetAI@?$GenericCreatureScript@UGuide@WalkingInShadows',
    '?GetAI@?$GenericCreatureScript@UReturnGuide@WalkingInShadows',
    '?GetAI@?$GenericCreatureScript@UVisitActor@WalkingInShadows',
    '?Acknowledge@PlaceShard@WalkingInShadows@@',
    '?Acknowledge@TakeHeart@WalkingInShadows@@',
    '?Register@ChannelExpiry@WalkingInShadows@@',
)
for handler in handlers:
    native['symbol'](handler)
    assert re.search(r'^\s+\w+:\w+\s+' + re.escape(handler) +
                     r'[^\r\n]*scripts:class_hall_artifact_onboarding\.obj$', linked_map, re.MULTILINE), handler

for name in ('VisitActor', 'Guide', 'ReturnGuide', 'Flight', 'PlaceShard', 'TakeHeart', 'ChannelTarget', 'ChannelExpiry'):
    assert b'WalkingInShadows::' + name.encode() + b'\x00' in native['binary'], name

edges = {
    '?Board@Flight@WalkingInShadows@@': ('?ActivateTaxiPathTo@Player@@QEAA_NII', '?KilledMonsterCredit@Player@@'),
    '?Publish@WalkingInShadows@@': ('?SummonCreature@Map@@', '?BindQuestObject@Player@@'),
    '?Acknowledge@TakeHeart@WalkingInShadows@@': ('?DespawnOrUnsummon@Creature@@', '?AddQuestDelayedEvent@Player@@'),
    '?OnExpiry@ChannelExpiry@WalkingInShadows@@': ('?Remember@WalkingInShadows@@',),
    '?OnBeforeLogout@PlayerVisit@WalkingInShadows@@': ('?ClearVisit@WalkingInShadows@@',),
}
for source, targets in edges.items():
    actual = native['calls'](source)
    for target in targets:
        assert any(native['resolve'](address) in actual for name, address in native['symbols'].items()
                   if name.startswith(target)), f'Missing linked call {source} -> {target}'

print('PASS linked Walking in Shadows flights, quest-scoped actors, aura-expiry receipts and logout cleanup.')
