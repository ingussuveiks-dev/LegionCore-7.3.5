"""Verify the linked garrison gossip and weekly Armory reward path."""
from pathlib import Path
import runpy

native = runpy.run_path(str(Path(__file__).with_name("verify_sealing_fate_release.py")))
calls, symbol = native["calls"], native["symbol"]
claim = "?CanClaimArmory@SealingFate@@"
reward = "?RewardQuest@Player@@QEAAXPEBVQuest@@IPEAVObject@@_N@Z"

for caller, target in (
    ("?PrepareGossipMenu@Player@@", claim),
    ("?OnGossipSelect@Player@@", claim),
    ("?OnGossipSelect@Player@@", reward),
    (reward, claim),
    (reward, "?_SaveWeeklyQuestStatus@Player@@"),
    (claim, "?GetPlotWithBuildingType@Garrison@@"),
):
    assert symbol(target) in calls(caller), f"Missing linked call {caller} -> {target}"

print("PASS: linked active garrison plot, Armory gossip and weekly receipt")
