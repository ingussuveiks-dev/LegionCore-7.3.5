"""Verify linked Council progression, raid binding and corpse quest loot."""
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
death = "?CreatureDies" + instance
combat = "?EnterCombatForScript" + instance
reset = "?Update" + instance
kill = "?Kill@Unit@@"
fill = "?FillLoot@Loot@@QEAA_NIAEBVLootStore@@PEAVPlayer@@_N2PEBVWorldObject@@PEBV"
restriction = "?RestrictHellfireTomeLoot@"
for caller, callee in (
    (death, "?CreditScriptedEncounter@InstanceScript@@"),
    (combat, "?SendEncounterUnit@InstanceScript@@"),
    (reset, "?Respawn@Creature@@"),
    (reset, "?SummonCreatureGroup@Unit@@"),
    (kill, "?PermBindAllPlayers@InstanceMap@@"),
    (restriction, "?AddPlayerLootCooldown@Player@@"),
    (restriction, "?HasQuestForItem@Player@@"),
):
    assert symbol(callee) in calls(caller), (caller, callee)
assert calls(fill, ordered=True).count(symbol(restriction)) >= 2

for prefix, obj in (
    (kill, "Unit.obj"),
    (fill, "LootMgr.obj"),
    (restriction, "LootMgr.obj"),
    (death, "instance_hellfire_citadel.obj"),
    ("?SetGuidData" + instance, "instance_hellfire_citadel.obj"),
    ("?GetGuidData" + instance, "instance_hellfire_citadel.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked Council death, reset, raid binding, shared weekly loot and dedicated corpse tables")
