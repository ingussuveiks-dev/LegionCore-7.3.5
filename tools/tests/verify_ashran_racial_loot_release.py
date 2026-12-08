"""Verify that the Ashran death receipt and packet paths are linked."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]

death = calls("?HandlePlayerKilled@OutdoorPvPAshran@@")
assert symbol("?ModifyCurrency@Player@@") in death
assert any(address in death and "CorpseLoot@OutdoorPvPAshran" in name
           for name, address in native["symbols"].items())

fill = calls("?FillCustomPvPLoots@OutdoorPvPAshran@@")
for dependency in ("?AllowedForPlayer@Loot@@", "?AddItem@Loot@@", "?FillCurrencyLoot@Loot@@"):
    assert symbol(dependency) in fill

for entry in ("?HandleAutostoreLootItemOpcode@WorldSession@@", "?StoreLootItem@Player@@"):
    assert symbol("?GetCorpse@ObjectAccessor@@") in calls(entry)
    assert symbol("?GetPersonalLoot@Player@@") in calls(entry)

print("PASS linked Ashran death receipts, native fragment and item loot, and owned corpse packet checks.")
