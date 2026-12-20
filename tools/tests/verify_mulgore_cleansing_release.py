"""Verify the linked Mulgore item-use and abandonment paths."""

from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)


def verify_calls(prefix, obj, *callees):
    name, = [name for name in native["symbols"] if name.startswith(prefix)]
    pattern = rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f(?: i)?\s+{obj}\.obj$"
    assert re.search(pattern, mapping, re.M), name
    calls = native["calls"](name)
    for callee in callees:
        assert native["symbol"](callee) in calls, (name, callee)


verify_calls("?CheckCast@Spell@@", "Spell", "?GetQuestCancellationReceipt@Player@@")
verify_calls("?IsWellInRange@MulgoreCleansing@@", "Spell", "?InSamePhase@WorldObject@@")
verify_calls("?EffectQuestComplete@Spell@@", "SpellEffects", "?IsWellInRange@MulgoreCleansing@@",
             "?GetQuestCancellationReceipt@Player@@", "?CompleteQuest@Player@@", "?TakeCastItem@Spell@@")
verify_calls("?TakeQuestSourceItem@Player@@", "Player", "?GetQuestStatus@Player@@")

wells = (
    (4975, 24440, 5411, 2913, 32659, 6),
    (4977, 24456, 5415, 2911, 32604, 7),
    (4978, 24524, 5416, 2909, 139488, 8),
)
for row in wells:
    assert struct.pack("<6I", *row) in native["binary"], row

print("PASS linked Mulgore accepted attempts, placed spell focuses, totem consumption and abandonment dispatch")
