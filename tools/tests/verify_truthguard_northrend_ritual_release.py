"""Verify the linked Shield Hill ritual and scoped gravestone interaction."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
assert symbol("?AddSC_howling_fjord@@") in calls("?AddNorthrendScripts@@")
for script in (b"go_truthguard_saga_grave", b"scene_truthguard_northrend_ritual"):
    assert script + b"\0" in native["binary"], script

scene = calls("?OnTrigger@scene_truthguard_northrend_ritual@")
assert any(address in scene for name, address in native["symbols"].items()
           if name.startswith("?CastSpell@Unit@@"))
assert symbol("?GetQuestObjectiveData@Player@@QEBAHII@Z") in scene
assert any(symbol("?isInLineOfSight@Map@@") in calls(name)
           for name in native["symbols"]
           if name.startswith(("?CanReachSagaGrave@", "?GossipUse@go_truthguard_saga_grave@")))

print("PASS linked Shield Hill scene credit and source-specific grave reachability.")
