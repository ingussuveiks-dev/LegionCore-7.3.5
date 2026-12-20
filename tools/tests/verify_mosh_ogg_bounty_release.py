"""Verify the released Mosh'Ogg Bounty cast, admission and abandonment paths."""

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


def verify_function(prefix, object_name, constants, callees):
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


verify_function("?ProcessAction@SmartScript@@", "SmartScript", (80277,), (
    "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@IW4TriggerCastFlags@@",
    "?isTappedBy@Creature@@",
))
verify_function("?CheckCast@Spell@@", "Spell", (80277, 26400, 58205, 58490), (
    "?CanStoreItem@Player@@QEBA?AW4InventoryResult@@EEAEAV?$vector@UItemPosCount@@V?$allocator@UItemPosCount@@@std@@@std@@II",
    "?SendEquipError@Player@@",
))
verify_function("?TakeQuestSourceItem@Player@@", "Player", (26400, 58205, 58490), (
    "?GetQuestStatus@Player@@",
))

print("PASS linked Mosh'Ogg actor cast, quest and inventory admission, and shared-item abandonment")
