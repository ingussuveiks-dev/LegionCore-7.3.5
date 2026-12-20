"""Verify the linked regional blockade, mission and chart receipt paths."""
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)
mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == struct.unpack_from("<I", native["binary"], native["pe"] + 8)[0]

calls = native["calls"]
symbol = native["symbol"]
start = "?CanStartLegendaryFleetMission@Garrison@@"
blockade = "?CanStartRegionalNavalBlockade@Garrison@@"
victory = "?RecordNavalBlockadeVictory@Garrison@@"
claim = "?RecordLegendaryFleetClaim@Garrison@@"
refresh = "?RefreshLegendaryFleetMissions@Garrison@@"
receipt = "?HasLegendaryFleetChartReceipt@Garrison@@"
reward = "?RewardMission@Garrison@@"
quest_reward = "?CanRewardQuest@Player@@QEAA_NPEBVQuest@@_N"

for caller, callee in (
    ("?Start@Mission@@", start),
    ("?Start@Mission@@", blockade),
    ("?Complete@Mission@@", victory),
    ("?Complete@Mission@@", refresh),
    ("?BonusRoll@Mission@@", reward),
    ("?BonusRoll@Mission@@", claim),
    (reward, "?StoreNewItem@Player@@QEAAPEAVItem@@"),
    (quest_reward, receipt),
    ("?OnEnterMap@Player@@", refresh),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (start, "Garrison.obj"),
    (victory, "Garrison.obj"),
    (receipt, "Garrison.obj"),
    ("?Start@Mission@@", "GarrisonMission.obj"),
    ("?BonusRoll@Mission@@", "GarrisonMission.obj"),
    (quest_reward, "Player.obj"),
    ("?HandleGarrisonOpenMissionNpc@WorldSession@@", "GarrisonHandler.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked regional blockades, ordered mission claims and native chart storage and turn-in")
