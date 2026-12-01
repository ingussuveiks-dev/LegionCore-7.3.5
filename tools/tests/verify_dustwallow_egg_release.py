"""Verify the linked opening and activation dispatch for both Dustwallow egg quests."""

from pathlib import Path
import re
import runpy
import struct

check = runpy.run_path(str(Path(__file__).with_name("verify_frost_scene_equip_release.py")))
native = check["n"]
tables = {}
with (native["args"].release / "worldserver.map").open(errors="replace") as stream:
    for line in stream:
        match = re.match(r"\s+\w+:\w+\s+\?Eggs@DustwallowEggs@@\S*\s+(\w{16})\s+GAME:(\S+)", line)
        if match:
            tables[match[2]] = int(match[1], 16)

use = "?Use@GameObject@@QEAAXPEAVUnit@@I@Z"
send = "?SendLoot@Spell@@"
for caller, module in ((use, "GameObject.obj"), (send, "SpellEffects.obj")):
    table = tables[module]
    identifiers = struct.unpack_from("<8I", native["binary"], native["offset"](table))
    assert identifiers == (205267, 25051, 1691, 3365, 20359, 27415, 99, 8386), identifiers
    assert any(table <= address < table + 32 for address in check["refs"](caller)), caller

opening = "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAVGameObject@@I_N"
assert native["symbol"](opening) in native["calls"](use), "Gameobject use must begin the native opening cast"
assert native["symbol"](use) in native["calls"](send), "The completed native opening must reach gameobject use"
print("PASS: linked egg lookup, actual native opening and completed-lock activation for both quests")
