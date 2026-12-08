"""Verify the linked Stormstout Brewery wave and encounter transitions."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
assert symbol("?AddSC_instance_stormstout_brewery@@") in calls("?AddPandariaScripts@@")
assert symbol("?AddSC_boss_yan_zhu@@") in calls("?AddPandariaScripts@@")

instance = "instance_stormstout_brewery_InstanceMapScript@"
update = calls("?Update@" + instance)
assert any(address in update for name, address in native["symbols"].items()
           if name.startswith("?SummonCreature@WorldObject@@"))
assert any(address in update for name, address in native["symbols"].items()
           if name.startswith("?CastSpell@Unit@@"))
death = calls("?CreatureDies@" + instance)
assert symbol("?SaveToDB@InstanceScript@@") in death
assert symbol("?RevealYanZhu@" + instance) in death

print("PASS linked tasting room summons, spawn spells, saved wave completions and the original Yan-Zhu.")
