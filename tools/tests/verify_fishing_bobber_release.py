"""Verify that the linked hook selection uses the angler and the bobber."""

import re
import runpy
import struct
from pathlib import Path


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
release = native["args"].release
binary = native["binary"]
symbol = native["symbol"]
calls = native["calls"]
mapping = (release / "worldserver.map").read_text(errors="replace")
stamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert stamp and int(stamp[1], 16) == struct.unpack_from("<I", binary, native["pe"] + 8)[0]

bobber_use = calls("?Use@GameObject@@QEAAXPEAVUnit@@I@Z")
constructor = "??0NearestGameObjectFishingHole@Trinity@@QEAA@AEBVWorldObject@@AEBVPlayer@@"
assert symbol(constructor) in bobber_use, "The fishing branch does not pass the angler and the float"
candidate = calls("??RNearestGameObjectFishingHole@Trinity@@")
for check in ("?InSamePhase@WorldObject@@", "?CanTargetQuestObject@WorldObject@@", "?IsWithinDist@WorldObject@@"):
    assert symbol(check) in candidate, f"The linked school selection is missing {check}"

print("PASS linked fishing dispatch uses the actual angler for school eligibility and the float for distance")
