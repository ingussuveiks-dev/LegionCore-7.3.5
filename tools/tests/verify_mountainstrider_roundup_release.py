"""Verify the linked stable arrival uses the quest's native vehicle and credit paths."""
from pathlib import Path
import runpy

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
calls, symbol = native["calls"], native["symbol"]

arrival = "?TryReturnMountainstrider@"
credit = "??R<lambda_1>@?1??TryReturnMountainstrider@"
for caller, target in (
    ("?MoveInLineOfSight@SmartAI@@", arrival),
    (arrival, "?GetPassenger@Vehicle@@"),
    (arrival, "?RemoveAurasDueToSpell@Unit@@QEAAXIVObjectGuid@@"),
    (arrival, credit),
    (arrival, "?DespawnOrUnsummon@Creature@@"),
    (credit, "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@I@Z"),
):
    assert symbol(target) in calls(caller), f"Missing linked call {caller} -> {target}"

print("PASS: linked Mountainstrider arrival, seat, dismount, exact credit and despawn")
