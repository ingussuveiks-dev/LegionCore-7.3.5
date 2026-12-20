"""Verify the linked Orno quest controller and its native combat dispatch."""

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


def verify_function(prefix, constants=(), callees=()):
    name, = [name for name in native["symbols"] if name.startswith(prefix)]
    pattern = rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f(?: i)?\s+zone_mulgore\.obj$"
    assert re.search(pattern, mapping, re.M), name
    address = native["symbol"](name)
    index = bisect.bisect_right(native["starts"], address - native["base"]) - 1
    begin, end, unwind = native["functions"][index]
    assert begin <= address - native["base"] < end, name
    origin = native["root"](begin, unwind)
    for next_begin, next_end, next_unwind in native["functions"][index + 1:]:
        if next_begin != end or native["root"](next_begin, next_unwind) != origin:
            break
        end = next_end
    start = native["offset"](address)
    body = native["binary"][start:start + native["base"] + end - address]
    for constant in constants:
        assert struct.pack("<I", constant) in body, (name, constant)
    calls = native["calls"](name)
    for callee in callees:
        assert native["symbol"](callee) in calls, (name, callee)


controller = "@npc_mulgore_orno_war_dance@"
verify_function("?AddSC_mulgore@@")
verify_function("?CanParticipate" + controller, (24540,), ("?GetQuestStatus@Player@@",))
verify_function("?DamageTakenAfterScaling" + controller, (11298994,), (
    "?DamageTakenAfterScaling@SmartAI@@", "?GetCharmerOrOwnerPlayerOrPlayerItself@Unit@@", "?isTappedBy@Creature@@",
))
verify_function("?UpdateAI" + controller, (37058, 69827, 69834, 69830, 69879), (
    "?UpdateAI@SmartAI@@", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N", "?Kill@Unit@@", "?GetQuestCancellationReceipt@Player@@",
))
verify_function("?JustDied" + controller, (42893,), ("?JustDied@SmartAI@@",))

print("PASS linked War Dance tap and attempt admission, native ambush, combat and death dispatch")
