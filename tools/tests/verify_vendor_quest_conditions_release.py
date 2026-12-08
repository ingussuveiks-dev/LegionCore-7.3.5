"""Verify that native item purchases enforce both existing vendor condition scopes."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
buyer = '?BuyItemFromVendorSlot@Player@@'
calls = native['calls'](buyer)
for prefix in (
    '?GetConditionsForNpcVendorEvent@ConditionMgr@@',
    '?GetConditionsForNotGroupedEntry@ConditionMgr@@',
    '?IsObjectMeetToConditions@ConditionMgr@@',
):
    assert any(native['resolve'](address) in calls for name, address in native['symbols'].items()
               if name.startswith(prefix)), f'Missing linked vendor purchase condition {prefix}'

print('PASS linked native item purchase applies the vendor-specific and item-wide stock conditions.')
