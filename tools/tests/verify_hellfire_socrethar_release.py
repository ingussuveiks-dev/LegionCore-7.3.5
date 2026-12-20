"""Verify the linked Socrethar phase, vehicle and original trophies paths."""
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
expose = "?ExposeSocrethar" + instance
victory = "?FinishSocrethar" + instance
chest = "?OnLootChestOpen" + instance
admission = "?CheckCast@spell_hfc_socrethar_incomplete_binding@"
soul_target = "?SelectSoul@spell_hfc_socrethar_owned_soul@"

for caller, callee in (
    ("?SetGuidData" + instance, expose),
    ("?CreatureDies" + instance, victory),
    (victory, "?CreditScriptedEncounter@InstanceScript@@"),
    (victory, "?RecordTrophiesLoot" + instance),
    (victory, "?RemoveAllPassengers@Vehicle@@"),
    ("?RecordTrophiesLoot" + instance, "?AddPlayerLootCooldown@Player@@"),
    (admission, "?IsWithinLOS@WorldObject@@"),
    ("?CheckCast@Spell@@", "?IsWithinLOS@WorldObject@@"),
    (chest, "?FillQuestLoot@Loot@@"),
    ("?SendLoot@Player@@", "?IsInPersonnalVisibilityList@WorldObject@@"),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (expose, "instance_hellfire_citadel.obj"),
    (victory, "instance_hellfire_citadel.obj"),
    (admission, "instance_hellfire_citadel.obj"),
    (soul_target, "instance_hellfire_citadel.obj"),
    ("?CheckCast@Spell@@", "Spell.obj"),
    ("?SendLoot@Player@@", "Player.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked Socrethar ejection, scoped vehicle access, actual Soul victory and weekly chest")
