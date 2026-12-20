"""Verify the linked Hellfire Assault cannon, gate and recipient paths."""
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
instance = "@instance_hellfire_citadel_InstanceMapScript@instance_hellfire_citadel@@"
cannon = "?MoveInLineOfSight@HellfireAssaultCannonAI@"
damage = "?DamageTaken@HellfireAssaultGateAI@"
victory = "?SetGuidData" + instance
weekly = "?RecordTrophiesLoot" + instance
loot = "?SendLoot@Player@@"
for caller, callee in (
    (cannon, "?ProcessEventsFor@SmartScript@@"),
    (damage, "?SetLootRecipient@Creature@@"),
    (victory, "?CreditScriptedEncounter@InstanceScript@@"),
    (victory, "?HandleGameObject@InstanceScript@@"),
    (weekly, "?AddPlayerLootCooldown@Player@@"),
    ("?OnLootChestOpen" + instance, "?FillQuestLoot@Loot@@"),
    (loot, "?IsInPersonnalVisibilityList@WorldObject@@"),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (cannon, "instance_hellfire_citadel.obj"),
    (damage, "instance_hellfire_citadel.obj"),
    (victory, "instance_hellfire_citadel.obj"),
    (weekly, "instance_hellfire_citadel.obj"),
    ("?IsSmart@SmartScript@@", "SmartScript.obj"),
    (loot, "Player.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked Hellfire Assault cannon delivery, lethal breach, weekly roll and chest access")
