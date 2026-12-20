"""Verify the linked Greely reward dispatch and personal recovery handler."""

import bisect
from pathlib import Path
import re
import struct
import sys

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
baseline = "--baseline" in sys.argv
if baseline:
    sys.argv.remove("--baseline")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)


def linked(prefix, obj):
    name, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?{re.escape(obj)}$",
        mapping, re.M,
    ), name
    return name


trigger = linked("?EffectTriggerSpell@Spell@@", "SpellEffects.obj")
address = native["symbol"](trigger)
rva = address - native["base"]
index = bisect.bisect_right(native["starts"], rva) - 1
start, end, _ = native["functions"][index]
assert start <= rva < end
offset = native["offset"](address)
body = native["binary"][offset:offset + end - rva]
old_greely_branch = struct.pack("<I", 73603) in body
assert old_greely_branch == baseline
if baseline:
    print("EXPECTED COUNTERFACTUAL: linked spell dispatcher suppresses the Greely reward triggers")
else:
    assert struct.pack("<I", 204448) in body, "The unrelated Scorpyron exception must remain"
    recovery = linked("?HandleScript@spell_kcgyi_assistant_greely_SpellScript@", "lost_isles.obj")
    calls = native["calls"](recovery)
    for prefix in ("?CanHaveMineAssistant@", "?GetCreature@ObjectAccessor@@", "?CastSpell@Unit@@"):
        assert any(native["symbol"](name) in calls for name in native["symbols"] if name.startswith(prefix)), prefix
    lifecycle = linked("?UpdateAI@MineAssistantAI@", "lost_isles.obj")
    assert native["symbol"]("?MoveFollow@MotionMaster@@") in native["calls"](lifecycle)
    assert native["symbol"]("?UpdateAI@SmartAI@@") in native["calls"](lifecycle)
    completion = linked("?OnQuestComplete@player_lost_isles_mine_assistant@", "lost_isles.obj")
    assert native["symbol"]("?GetCreature@ObjectAccessor@@") in native["calls"](completion)
    print("PASS linked Greely reward dispatch, owner summon lookup and gated resummon")
