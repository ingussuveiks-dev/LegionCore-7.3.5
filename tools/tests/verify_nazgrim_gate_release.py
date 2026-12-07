"""Verify the linked seated cast and private quest portal in the Release PE."""

import bisect
from pathlib import Path
import runpy
import struct

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
base = native["base"]
symbol = native["symbol"]
calls = native["calls"]


def body(prefix):
    address = symbol(prefix)
    index = bisect.bisect_right(native["starts"], address - base) - 1
    begin, end, _ = native["functions"][index]
    assert begin <= address - base < end, f"Missing linked function {prefix}"
    return native["binary"][native["offset"](address):native["offset"](base + end - 1) + 1]


cast = "?CheckCast@Spell@@"
publish = "?EffectTransmitted@Spell@@"
use = "?Use@GameObject@@QEAAXPEAVUnit@@I@Z"

for path, entries in ((cast, (220016, 107602)), (publish, (220016, 252392, 42484)), (use, (220016, 252392))):
    instructions = body(path)
    for entry in entries:
        assert struct.pack("<I", entry) in instructions, f"Missing linked Nazgrim identifier {entry} in {path}"

for target in ("?BindQuestObject@Player@@", "?EnableQuestScopedCollision@GameObject@@"):
    assert symbol(target) in calls(publish), f"Missing linked gate call {target}"

print("PASS: linked Nazgrim seat admission, Death Gate creation, quest scope, collision and use")
