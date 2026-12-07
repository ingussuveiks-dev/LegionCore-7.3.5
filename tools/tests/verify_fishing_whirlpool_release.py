"""Verify the linked whirlpool entrance gate and fishing dispatch."""

import re
import runpy
import struct
from pathlib import Path


fishing = runpy.run_path(str(Path(__file__).with_name("verify_fishing_bobber_release.py")))
native = fishing["native"]
binary = fishing["binary"]
mapping = fishing["mapping"]

gate = re.search(
    r"^\s+\w+:\w+\s+\?gatedEntries@\S*IsTriggerMeets@SmartEventObject\S+\s+([0-9A-Fa-f]{16})\s+game:SmartAI\.obj",
    mapping,
    re.MULTILINE,
)
assert gate, "The linked SmartEventObject gate table is missing"
gate_offset = native["offset"](int(gate[1], 16))
existing = (
    197, 200, 203, 204, 205, 208, 209, 210, 211, 212, 213, 214,
    215, 217, 218, 219, 220, 221, 222, 223, 224, 225, 226, 227,
    229, 230, 231, 232, 233, 307, 308, 309, 323, 331, 332, 367, 501, 533,
)
assert struct.unpack_from(f"<{len(existing) + 1}I", binary, gate_offset) == (*existing, 2610)

print("PASS linked SmartEventObject gate retains existing entries and rechecks Whirlpool entry 2610")
