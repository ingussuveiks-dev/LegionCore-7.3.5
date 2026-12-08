"""Verify the linked pickpocket loot filter and currency claim."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name('verify_scenario_lfg_release.py')))
edges = {
    '?FillLoot@Loot@@': ('?FilterPocketLoot@AlabasCoins@@',),
    '?StoreLootItem@Player@@': (
        '?FindReward@AlabasCoins@@', '?LampTier@AlabasCoins@@',
        '?SendNotifyLootItemRemoved@Player@@', '?ModifyCurrency@Player@@',
    ),
}
for source, targets in edges.items():
    linked_sources = [name for name in native['symbols'] if name.startswith(source)]
    assert linked_sources, f'Missing linked pickpocket path {source}'
    actual = set().union(*(native['calls'](name) for name in linked_sources))
    for target in targets:
        assert any(native['resolve'](address) in actual for name, address in native['symbols'].items()
                   if name.startswith(target)), f'Missing linked pickpocket action {source} -> {target}'

print('PASS linked pickpocket loot filtering, lamp eligibility and native currency claim.')
