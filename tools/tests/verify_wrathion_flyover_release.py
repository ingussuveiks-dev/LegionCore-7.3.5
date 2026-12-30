"""Verify that the Talador area trigger links the actual Wrathion spline."""

from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == struct.unpack_from("<I", native["binary"], native["pe"] + 8)[0]

trigger = "?OnTrigger@at_talador_cooking_the_books@"
start = "?StartWrathionFlyover@"
update = "?UpdateAI@WrathionFlyoverAI@"
for caller, callee in (
    (trigger, start),
    (start, "?PublishTowerActor@KhadgarTask@@"),
    (start, "?Launch@MoveSplineInit@Movement@@"),
    (update, "?getQuestStatus@Player@@"),
):
    assert native["symbol"](callee) in native["calls"](caller), (caller, callee)

for prefix in (trigger, start, update):
    pattern = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-f]{{16}}\s+f(?: i)?\s+zone_talador\.obj$"
    assert re.search(pattern, mapping, re.M | re.I), prefix

print("PASS linked exterior trigger, scoped summon, flying spline and live attempt receipt")
