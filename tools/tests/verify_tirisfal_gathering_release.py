"""Verify linked native gathering-abandonment rules and shared quest materials."""

from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

prefix = "?TakeQuestSourceItem@Player@@"
name, = (name for name in native["symbols"] if name.startswith(prefix))
assert re.search(rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f\s+Player\.obj$", mapping, re.M)
calls = native["calls"](name)
for callee in ("?GetQuestStatus@Player@@", "?GetItemCount@Player@@", "?DestroyItemCount@Player@@QEAA"):
    matches = [symbol for symbol in native["symbols"] if symbol.startswith(callee)]
    assert any(native["symbol"](symbol) in calls for symbol in matches), callee

rows = (
    (25090, 404, 2855, 7, 0, 0, 0, 0, 0),
    (25004, 426, 3162, 5, 3163, 3, 0, 0, 0),
    (25029, 354, 2828, 1, 2829, 1, 2830, 1, 0),
    (24975, 365, 2846, 10, 0, 0, 0, 0, 0),
    (24988, 375, 2876, 5, 0, 0, 0, 0, 0),
    (24990, 367, 2858, 5, 0, 0, 0, 0, 0),
    (24994, 5482, 13702, 10, 0, 0, 0, 0, 0),
    (24995, 368, 2859, 5, 0, 0, 0, 0, 0),
    (24997, 358, 2834, 6, 0, 0, 0, 0, 8),
    (24998, 398, 3635, 1, 0, 0, 0, 0, 0),
    (25013, 369, 2872, 4, 0, 0, 0, 0, 0),
    (25038, 5481, 12737, 3, 0, 0, 0, 0, 0),
    (25262, 827, 4871, 6, 0, 0, 0, 0, 0),
    (14014, 0, 46828, 8, 0, 0, 0, 0, 0),
    (14241, 0, 49424, 1, 0, 0, 0, 0, 0),
    (24741, 0, 50239, 5, 0, 0, 0, 0, 0),
    (24744, 0, 50261, 1, 0, 0, 0, 0, 0),
    (24816, 0, 50381, 5, 0, 0, 0, 0, 0),
    (24859, 0, 50437, 5, 0, 0, 0, 0, 0),
    (24946, 0, 52024, 5, 0, 0, 0, 0, 0),
    (24954, 0, 52035, 5, 0, 0, 0, 0, 0),
    (25093, 0, 52346, 1, 52347, 1, 52349, 1, 0),
    (25110, 0, 52483, 0, 0, 0, 0, 0, 0),
    (25201, 0, 52530, 8, 0, 0, 0, 0, 0),
    (25202, 0, 52531, 1, 0, 0, 0, 0, 0),
    (25243, 0, 52559, 1, 0, 0, 0, 0, 0),
)
for row in rows:
    assert struct.pack("<9I", *row) in native["binary"], row

print("PASS linked Tirisfal, Durotar and Lost Isles material removal, saved quest aliases and shared item count dispatch")
