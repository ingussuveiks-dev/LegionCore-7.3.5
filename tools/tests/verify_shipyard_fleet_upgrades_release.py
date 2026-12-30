"""Verify linked shipyard victory, plot upgrades and native order admission."""
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)
binary = native["binary"]
mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == struct.unpack_from("<I", binary, native["pe"] + 8)[0]

calls = native["calls"]
symbol = native["symbol"]
criteria = "?SetShipyardUpgradeCriteria@?$AchievementMgr@VPlayer@@@@"
record = "?RecordShipyardVictory@Garrison@@"
refresh = "?RefreshShipyardUpgradeObjectives@Garrison@@"
upgrade = "?UpgradeShipyard@Garrison@@"
capacity = "?CanQueueShipyardOrder@Garrison@@"
reward = "?RewardQuest@Player@@"
reward_internal = "?RewardQuestInternal@Player@@"
for caller, callee in (
    ("?Complete@Mission@@", record),
    ("?Complete@Mission@@", refresh),
    (refresh, criteria),
    (refresh, "?AchieveCriteriaCredit@Player@@"),
    (reward, reward_internal),
    (reward_internal, upgrade),
    (reward_internal, "?SaveToDB@Garrison@@"),
    ("?CreateShipment@Garrison@@", capacity),
    ("?PlaceShipment@Garrison@@", capacity),
    ("?CheckCast@Spell@@", capacity),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (criteria, "AchievementMgr.obj"),
    (record, "Garrison.obj"),
    (refresh, "Garrison.obj"),
    (upgrade, "Garrison.obj"),
    ("?RestoreShipyard@Garrison@@", "Garrison.obj"),
    (capacity, "Garrison.obj"),
    ("?Complete@Mission@@", "GarrisonMission.obj"),
    (reward, "Player.obj"),
    (reward_internal, "Player.obj"),
    ("?CheckCast@Spell@@", "Spell.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked shipyard victory accounting, protected rank reward and native capacity admission")
