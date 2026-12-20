"""Verify the Raptor Egg lifetime argument in the linked x64 release."""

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

prefix = "?DamageTaken@npc_wild_clucker_eggAI@"
name, = (name for name in native["symbols"] if name.startswith(prefix))
assert re.search(rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$", mapping, re.M)
start = native["symbol"](prefix)
summon = native["symbol"]("?SummonGameObject@WorldObject@@QEAAPEAVGameObject@@IMMMMMMMMI")
base = native["base"]
functions = native["functions"]
index = bisect.bisect_right(native["starts"], start - base) - 1
begin, end, unwind = functions[index]
assert begin <= start - base < end
root = native["root"](begin, unwind)
for tail_begin, tail_end, tail_unwind in functions[index + 1:]:
    if tail_begin != end or native["root"](tail_begin, tail_unwind) != root:
        break
    end = tail_end

code = native["binary"]
at = native["offset"](start)
call_sites = [
    at + i for i in range(base + end - start - 4)
    if code[at + i] == 0xE8 and start + i + 5 + struct.unpack_from("<i", code, at + i + 1)[0] == summon
]
call, = call_sites
arguments = code[call - 100:call]
# This overload passes the entry in EDX and its integer lifetime at RSP + 0x50 before CALL.
assert b"\xba" + struct.pack("<I", 201974) in arguments
assert b"\xc7\x44\x24\x50" + struct.pack("<I", 30) in arguments
assert b"\xc7\x44\x24\x50" + struct.pack("<I", 30000) not in arguments
print("PASS linked Raptor Egg 201974 uses the native 30-second SummonGameObject argument")
