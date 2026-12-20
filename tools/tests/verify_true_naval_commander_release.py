"""Verify the linked prototype installation and naval blockade paths."""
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
fit = "?EffectInstallBlastFurnace@Spell@@"
check_slot = "?FindBlastFurnaceShip@Garrison@@"
install = "?InstallBlastFurnace@Garrison@@"
refresh = "?RefreshNavalBlockade@Garrison@@"
victory = "?HasWonNavalBlockade@Garrison@@"
slot_fill = "?FillShipEquipmentSlots@Follower@@"
for caller, callee in (
    ("?CheckCast@Spell@@", check_slot),
    (fit, install),
    (fit, "?TakeReagents@Spell@@"),
    (fit, refresh),
    (refresh, "?AchieveCriteriaCredit@Player@@"),
    ("?HandleGarrisonOpenMissionNpc@WorldSession@@", refresh),
    ("?CanRewardQuest@Player@@QEAA_NPEBVQuest@@_N", victory),
    ("?Complete@Mission@@", "?UpdateAchievementCriteria@Player@@"),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (fit, "SpellEffects.obj"),
    (check_slot, "Garrison.obj"),
    (install, "Garrison.obj"),
    (refresh, "Garrison.obj"),
    (victory, "Garrison.obj"),
    (slot_fill, "GarrisonFollower.obj"),
    ("?Complete@Mission@@", "GarrisonMission.obj"),
    ("?Start@Mission@@", "GarrisonMission.obj"),
    ("?UpdateAchievementCriteria@?$AchievementMgr@VPlayer@@@@", "AchievementMgr.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?:\s+i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked prototype admission, successful installation, protected reward and native naval criteria")
