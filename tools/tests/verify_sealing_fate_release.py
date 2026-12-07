"""Verify paid Ashran quest admission and weekly persistence in the linked PE."""
from pathlib import Path
import runpy

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
calls, symbol = native["calls"], native["symbol"]
can_acquire = "?CanAcquire@SealingFate@@"
can_reward = "?CanRewardQuest@Player@@QEAA_NPEBVQuest@@_N@Z"

for caller, target in (
    ("?CanSeeStartQuest@Player@@", can_acquire),
    ("?CanTakeQuest@Player@@", can_acquire),
    (can_reward, can_acquire),
    (can_reward, "?SatisfyQuestPreviousQuest@Player@@"),
    ("?RewardQuest@Player@@QEAAXPEBVQuest@@IPEAVObject@@_N@Z", "?_SaveWeeklyQuestStatus@Player@@"),
):
    assert symbol(target) in calls(caller), f"Missing linked call {caller} -> {target}"

print("PASS: linked Ashran quest offer, acceptance, reward and weekly persistence")
