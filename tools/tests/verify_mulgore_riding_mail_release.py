"""Verify that the linked acceptance and source-item paths keep the carried pamphlet."""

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

checks = {
    "?CanAddQuest@Player@@": "?GetItemByEntry@Player@@",
    "?GiveQuestSourceItem@Player@@": "?GetItemByEntry@Player@@",
    "?AddQuestAndCheckCompletion@Player@@": "?DestroyItem@Player@@",
}

for prefix, callee in checks.items():
    name, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f\s+Player\.obj$", mapping, re.M), name
    address = native["symbol"](name)
    rva = address - native["base"]
    index = bisect.bisect_right(native["starts"], rva) - 1
    begin, end, unwind = native["functions"][index]
    assert begin <= rva < end, name
    root = native["root"](begin, unwind)
    for next_begin, next_end, next_unwind in native["functions"][index + 1:]:
        if next_begin != end or native["root"](next_begin, next_unwind) != root:
            break
        end = next_end
    start = native["offset"](address)
    body = native["binary"][start:start + end - rva]
    for entry in (14087, 46884):
        assert struct.pack("<I", entry) in body, (name, entry)
    assert native["symbol"](callee) in native["calls"](name), (name, callee)

print("PASS linked riding quest admission, carried mailed pamphlet and quest-starter lifetime")
