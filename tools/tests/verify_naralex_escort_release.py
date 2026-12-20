"""Verify Wailing Caverns admission, boss ownership and flight in the linked PE."""

import bisect
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)


def verify_function(prefix, object_name, constants=(), callees=()):
    name, = [name for name in native["symbols"] if name.startswith(prefix)]
    pattern = rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f(?: i)?\s+{object_name}\.obj$"
    assert re.search(pattern, mapping, re.M), name
    address = native["symbol"](name)
    index = bisect.bisect_right(native["starts"], address - native["base"]) - 1
    _, end, _ = native["functions"][index]
    start = native["offset"](address)
    body = native["binary"][start:start + native["base"] + end - address]
    for constant in constants:
        assert struct.pack("<I", constant) in body, (name, constant)
    calls = native["calls"](name)
    for callee in callees:
        assert native["symbol"](callee) in calls, (name, callee)


instance = "@instance_wailing_caverns_InstanceMapScript@instance_wailing_caverns@@"
escort = "@npc_disciple_of_naralexAI@npc_disciple_of_naralex@@"
verify_function("?CreatureDies" + instance, "instance_wailing_caverns", callees=(
    "?GetCharmerOrOwnerPlayerOrPlayerItself@Unit@@", "?isTappedBy@Creature@@",
))
verify_function("?GetCreatureEntry" + instance, "instance_wailing_caverns", (201783, 3654))
verify_function("?SummonedCreatureDies" + escort, "wailing_caverns")
verify_function("?UpdateAI" + escort, "wailing_caverns", (3654,), ("?TakeCrowForm@",))
verify_function("?MovementInform" + escort, "wailing_caverns", callees=("?MovementInform@npc_escortAI@@",))
verify_function("?TakeCrowForm@", "wailing_caverns", (20857,), ("?SetDisplayId@Unit@@",))

print("PASS linked Fanglord death admission, Mutanus spawn ownership and separate crow exit movement")
