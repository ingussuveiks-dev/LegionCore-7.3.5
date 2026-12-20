"""Verify that the linked native kill reward queues the Southshore offer."""
from pathlib import Path
import bisect
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

dispatch = "?_RewardKillCredit@KillRewarder@@"
dispatcher, = [name for name in native["symbols"] if name.startswith(dispatch)]
callback, = [name for name in native["symbols"]
             if name.startswith("??R<lambda_1>") and dispatch in name]
for name in (dispatcher, callback):
    pattern = rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f(?: i)?\s+KillRewarder\.obj$"
    assert re.search(pattern, mapping, re.M), name

def function_bytes(name):
    address = native["symbol"](name)
    index = bisect.bisect_right(native["starts"], address - native["base"]) - 1
    _, end, _ = native["functions"][index]
    start = native["offset"](address)
    return native["binary"][start:start + native["base"] + end - address]

original = function_bytes(dispatcher)
queued = function_bytes(callback)
assert struct.pack("<I", 48319) in original
assert struct.pack("<I", 28329) in original and struct.pack("<I", 28329) in queued

calls = native["calls"](callback, ordered=True)
expected = [
    "?KilledMonster@Player@@QEAAXPEBUCreatureTemplate@@VObjectGuid@@I@Z",
    "?CanTakeQuest@Player@@",
    "?CanAddQuest@Player@@",
    "?AddQuestAndCheckCompletion@Player@@",
    "?SendQuestGiverQuestDetails@PlayerMenu@@",
]
position = 0
for target in expected:
    position = calls.index(native["symbol"](target), position) + 1

print("PASS linked Southshore slime death, native kill credit, eligibility, acceptance and quest details")
