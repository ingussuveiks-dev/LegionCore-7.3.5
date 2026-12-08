"""Verify that the scenario controller and native progress paths reached the Release PE."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
binary = native["binary"]

assert symbol("?AddSC_ravencrest_legacy@@") in calls("?AddLegionScripts@@")
assert symbol("?ExitVehicle@Unit@@") in calls("?Update@Encounter@RavencrestLegacy@@")
assert symbol("?SetControlled@Unit@@QEAAX_NW4UnitState@@I@Z") in calls("?HandleAuraModStun@AuraEffect@@")
assert symbol("?KilledMonsterCredit@Player@@AEAAX") in calls("?CreditRavencrestPortal@Player@@")

for binding in (
    "instance_ravencrest_legacy",
    "npc_ravencrest_legacy_interaction",
    "RavencrestLegacy::Closing",
    "RavencrestLegacy::Siphon",
    "RavencrestLegacy::SiphonLeech",
    "RavencrestLegacy::FinaleSpell",
    "RavencrestLegacy::Launch",
):
    assert binding.encode() + b"\0" in binary, f"Missing linked script name {binding}"

print("PASS linked Ravencrest registration, owned portal progress, retained Siphon channel and final dismount.")
