"""Verify the linked Blastshadow's Soulstone validation and impact paths."""

from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = (
    ("CheckTarget@spell_lost_isles_destroy_soulstone", "lost_isles.obj",
     ("?GetQuestCancellationReceipt@Player@@",)),
    ("DestroySoulstone@spell_lost_isles_destroy_soulstone", "lost_isles.obj",
     ("?TakeCastItem@Spell@@", "?RewardPlayerAndGroupAtEvent@Player@@")),
    ("TakeCastItem@Spell@", "Spell.obj", ()),
)

for handler, object_file, callees in checks:
    symbol, = (name for name in native["symbols"] if name.startswith(f"?{handler}@"))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(symbol)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?{re.escape(object_file)}$",
        mapping, re.M,
    ), symbol
    calls = native["calls"](symbol)
    for callee in callees:
        assert native["symbol"](callee) in calls, (handler, callee)

address = native["symbol"]("?TakeCastItem@Spell@@")
start = native["offset"](address)
rva = address - native["base"]
end, = (end for begin, end, _ in native["functions"] if begin <= rva < end)
body = native["binary"][start:start + end - rva]
for identifier in (73702, 52481):
    assert struct.pack("<I", identifier) in body, identifier

print("PASS linked Lost Isles corpse guards, item consumption and native group credit")
