"""Verify native currency balance notifications and both quest status transitions."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
changed = '?CurrencyChanged@Player@@'
assert native['symbol'](changed) in native['calls']('?ModifyCurrency@Player@@')
transitions = native['calls'](changed)
for path in ('?GetCurrency@Player@@', '?SetQuestObjectiveData@Player@@', '?CanCompleteQuest@Player@@',
             '?CompleteQuest@Player@@', '?SetQuestStatus@Player@@'):
    assert any(native['resolve'](address) in transitions for name, address in native['symbols'].items()
               if name.startswith(path)), f'Missing linked currency status path {path}'

print('PASS linked currency balance changes drive native quest completion and reopening.')
