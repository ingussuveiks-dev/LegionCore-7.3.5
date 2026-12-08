"""Verify the linked Frostfire quest scripts and attempt-bound mining."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
assert symbol("?AddSC_wod_frostfire_ridge@@") in calls("?AddDraenorScripts@@")
for script in (
    b"npc_frostfire_nashra",
    b"go_frostfire_fomic_ore",
    b"spell_frostfire_fomic_ore",
    b"scene_frostfire_smeltcraft",
):
    assert script + b"\0" in native["binary"], script

assert symbol("?GetQuestCancellationReceipt@Player@@") in calls("?CheckDeposit@spell_frostfire_fomic_ore@")
assert symbol("?PreventHitDefaultEffect@SpellScript@@") in calls("?CheckHit@spell_frostfire_fomic_ore@")

print("PASS linked Frostfire actors, scene and attempt-bound Fomic Ore mining.")
