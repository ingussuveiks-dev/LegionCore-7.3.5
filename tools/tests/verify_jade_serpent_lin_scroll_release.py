"""Check that the linked Pandaria scripts include the scroll and its encounter."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
pandaria = calls("?AddPandariaScripts@@")
assert symbol("?AddSC_instance_temple_of_jade_serpent@@") in pandaria
assert symbol("?AddSC_boss_sha_of_doubt@@") in pandaria
for script in (
    b"go_jade_serpent_lin_family_scroll",
    b"npc_jade_serpent_lin_da_gu",
    b"spell_jade_serpent_lin_terrace_missiles",
    b"at_jade_serpent_lin_terrace_field",
):
    assert script + b"\0" in native["binary"], script

death = calls("?OnUnitDeath@instance_temple_of_jade_serpent_InstanceMapScript@")
assert symbol("?SaveToDB@InstanceScript@@") in death
summon = calls("?SummonGhost@go_jade_serpent_lin_family_scroll@")
assert any(address in summon for name, address in native["symbols"].items()
           if name.startswith("?SummonCreature@WorldObject@@"))
missiles = calls("?LaunchMissiles@spell_jade_serpent_lin_terrace_missiles@")
assert any(address in missiles for name, address in native["symbols"].items()
           if name.startswith("?CastSpell@Unit@@"))

print("PASS linked Jade Serpent boss receipt, scroll summon and terrace spells.")
