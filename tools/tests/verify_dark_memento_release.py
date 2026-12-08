"""Verify the live Legion loader and the Dark Memento native gossip actions."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
register = '?AddSC_dark_memento@@'
assert native['symbol'](register) in native['calls']('?AddLegionScripts@@'), 'Legion loader omits Dark Memento'
assert b'DarkMemento::LodgeGossip\x00' in native['binary'], 'Gossip script binding is absent'

gossip = '?sGossipSelect@LodgeGossip@DarkMemento@@'
calls = native['calls'](gossip)
for prefix in ('?GetQuestRewardStatus@Player@@', '?HasItemCount@Player@@',
               '?DestroyItemCount@Player@@', '?CompleteQuest@Player@@'):
    assert any(native['resolve'](address) in calls for name, address in native['symbols'].items()
               if name.startswith(prefix)), f'Missing linked Dark Memento action {prefix}'

print('PASS linked Dark Memento loader, inventory check, rose exchange and native quest receipts.')
