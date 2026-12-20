"""Verify the linked quest receipt, private blueprint and specialist handler."""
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
specialist = "?OnGossipSelect@npc_draenor_naval_equipment_specialist@"
refresh = "?RefreshNavalEquipmentBlueprint@Garrison@@"
publish = "?PublishQuestDockObject@Garrison@@"
for caller, callee in (
    (specialist, refresh),
    ("?OnEnterMap@Player@@", refresh),
    (refresh, publish),
    (publish, "?BindQuestObject@Player@@"),
    (publish, "?EnableQuestScopedCollision@GameObject@@"),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (specialist, "zone_shadowmoon_valley.obj"),
    ("?AddSC_wod_shadowmoon_valley@@", "zone_shadowmoon_valley.obj"),
    ("?IsSpecialist@DraenorNavalEquipment@@", "Player.obj"),
    ("?OnEnterMap@Player@@", "Player.obj"),
    (refresh, "Garrison.obj"),
    (publish, "Garrison.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

assert b"npc_draenor_naval_equipment_specialist\x00" in binary
print("PASS linked specialist gossip, accepted blueprint scope, collision and map re-entry")
