"""Verify that the linked GameObject use path contains the Cove object admission."""
import bisect
from pathlib import Path
import runpy
import struct

native = runpy.run_path(str(Path(__file__).with_name("verify_echoes_research_release.py")))["native"]
address = native["symbol"]("?Use@GameObject@@QEAAXPEAVUnit@@I@Z")
base = native["base"]
index = bisect.bisect_right(native["starts"], address - base) - 1
begin, end, _ = native["functions"][index]
assert begin <= address - base < end, "Missing linked GameObject use body"
body = native["binary"][native["offset"](address):native["offset"](base + end - 1) + 1]

for value in (241908, 223095, 241909, 245862, 181199, 37495, 7348, 39576):
    assert struct.pack("<I", value) in body, f"Missing linked GameObject admission value {value}"

print("PASS: linked Cove treasure and weapon entries, spells, quest and area in GameObject::Use")
