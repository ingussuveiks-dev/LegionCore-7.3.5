"""Verify the linked captured-goblin launch and quest credit callbacks."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = (
    ("?SpellHit@npc_captured_goblinAI@", ("?CastSpell@Unit@@", "?RemoveFlag@Object@@", "?KilledMonsterCredit@Player@@")),
    ("?CorpseRemoved@npc_captured_goblinAI@", ("?Reset@EventMap@@",)),
    ("?UpdateAI@npc_captured_goblinAI@", ("?MovePoint@MotionMaster@@",)),
)

for prefix, callees in checks:
    name, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$",
        mapping, re.M,
    ), name
    calls = native["calls"](name)
    for callee in callees:
        assert any(native["symbol"](symbol) in calls for symbol in native["symbols"] if symbol.startswith(callee)), callee

print("PASS linked Escape Velocity launch, click flag transitions and native quest credit")
