"""Verify native scenario and quest progression in the linked Release executable."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
binary = native["binary"]

for script in ("AddSC_noodle_time", "AddSC_instance_noodle_time"):
    assert symbol(f"?{script}@@") in calls("?AddScenarioScripts@@")

assert symbol("?JoinLfg@LFGMgr@lfg@@") in calls("?OnGossipSelect@npc_halfhill_noodle_queue@@")
instance = "@instance_noodle_time_InstanceMapScript@instance_noodle_time@@"
assert symbol("?GetScenario@ScenarioMgr@@") in calls("?OnPlayerEnter" + instance)
assert symbol("?StartTimedAchievement@?$AchievementMgr@VScenario@@@@") in calls("?StartRound" + instance)
finish = calls("?CompleteRound" + instance)
assert symbol("?UpdateAchievementCriteria@Scenario@@QEAAXW4CriteriaTypes@@") in finish
assert symbol("?ExitVehicle@Unit@@") in finish

for binding in (
    "npc_halfhill_noodle_queue", "instance_noodle_time", "npc_noodle_time_interaction",
    "spell_noodle_time_cook", "spell_noodle_time_clear",
):
    assert binding.encode() + b"\0" in binary, f"Missing linked script name {binding}"

print("PASS linked Halfhill queue, native scenario progress bindings and trolley cleanup.")
