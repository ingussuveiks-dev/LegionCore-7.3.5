"""Verify native ensemble tracking and login recovery in a linked Release build."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
symbol, calls = native['symbol'], native['calls']
update = '?UpdateCompletedTransmogSets@CollectionMgr@@'
reward = '?RewardTransmogSetTracking@CollectionMgr@@'
refresh = '?RefreshTransmogSetTracking@CollectionMgr@@'

assert symbol(update) in calls('?AddTransmog@CollectionMgr@@')
assert symbol(update) in calls('?RemoveTransmogCondition@CollectionMgr@@')
assert symbol(reward) in calls(update) and symbol(reward) in calls(refresh)
assert symbol('?CompleteQuest@Player@@QEAAXI@Z') in calls(reward)
assert symbol('?AddTransmogSet@CollectionMgr@@') in calls('?EffectCollectItemAppearancesSet@Spell@@')

login_callbacks = [name for name in native['symbols']
                   if 'HandlePlayerLogin@WorldSession@@' in name and name.startswith('??R<lambda')]
assert any(symbol(refresh) in calls(name) for name in login_callbacks), 'The native login callback did not link collection refresh'
print('PASS linked native ensemble use, permanent collection credit and login recovery.')
