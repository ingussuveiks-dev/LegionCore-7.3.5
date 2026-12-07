"""Verify the linked Tanaan board, native credit and daily reward persistence."""
from pathlib import Path
import runpy

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
calls, symbol = native["calls"], native["symbol"]

for caller, target in (
    ("?GossipUse@go_tanaan_planning_map@", "?SendDisplayPlayerChoice@Player@@"),
    ("?OnPlayerChoiceResponse@tanaan_assault_daily@", "?Select@go_tanaan_planning_map@"),
    ("?Select@go_tanaan_planning_map@", "?AddQuestAndCheckCompletion@Player@@"),
    ("?EffectQuestComplete@Spell@@", "?SetDailyQuestStatus@Player@@"),
    ("?OnQuestReward@tanaan_assault_daily@", "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@I@Z"),
    ("?KilledMonster@Player@@QEAAXPEBUCreatureTemplate@@VObjectGuid@@I@Z", "?KilledMonsterCredit@Player@@AEAAXIVObjectGuid@@II@Z"),
    ("?RewardQuest@Player@@QEAAXPEBVQuest@@IPEAVObject@@_N@Z", "?_SaveDailyQuestStatus@Player@@"),
):
    assert symbol(target) in calls(caller), f"Missing linked call {caller} -> {target}"

print("PASS: linked Tanaan board choice, quest admission, tracking, credit and daily reward save")
