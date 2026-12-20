"""Verify native item admission and preserved Morale Boost rescue callbacks."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = (
    ("?CheckRescue@", ("?GetCastItem@SpellScript@@", "?GetExplTargetUnit@SpellScript@@", "?CanRescue@")),
    ("?CanRescue@", ("?GetQuestStatus@Player@@", "?GetQuestObjectiveData@Player@@")),
    ("?HandleScript@", ("?CanRescue@", "?KilledMonsterCredit@Player@@", "?DespawnOrUnsummon@Creature@@")),
)

for handler, callees in checks:
    name = f"{handler}spell_cola_zero_one_SpellScript@"
    linked, = (symbol for symbol in native["symbols"] if symbol.startswith(name))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(linked)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$",
        mapping, re.M,
    ), linked
    calls = native["calls"](linked)
    for callee in callees:
        assert any(native["symbol"](symbol) in calls for symbol in native["symbols"] if symbol.startswith(callee)), callee

print("PASS linked Morale Boost item admission, quest objectives and native rescue")
