"""Check the linked garrison daily admission and expiry paths."""

import runpy
from pathlib import Path


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
calls, symbol, binary = native["calls"], native["symbol"], native["binary"]
for name in (b"condition_draenor_dungeon_daily\0", b"condition_draenor_raid_weekly\0"):
    assert name in binary, f"Missing linked registration {name!r}"

for caller, callee in (
    ("?DailyReset@Player@@", "?RemoveActiveQuest@Player@@"),
    ("?OnConditionCheck@condition_draenor_dungeon_daily@@", "?GetGameTime@GameTime@@"),
    ("?InitDailyQuestResetTime@World@@", "?GetGameTime@GameTime@@"),
):
    assert symbol(callee) in calls(caller), f"Missing linked call {caller} -> {callee}"

print("PASS: linked garrison offer conditions, scheduled reset and active-quest removal")
