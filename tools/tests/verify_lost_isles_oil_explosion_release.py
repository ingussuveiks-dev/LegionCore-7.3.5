"""Verify the linked Lost Isles button, fire visibility, and private visual dispatch."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = {
    "?GossipUse@go_lost_isles_oil_button@": ("?AddQuestDelayedEvent@Player@@",),
    "?CanBeVisibleFor@go_lost_isles_oil_fire@": ("?GetQuestStatus@Player@@", "?HasAura@Unit@@"),
    "?ShowOilExplosion@": (
        "?GetQuestObjectiveData@Player@@QEBAHII@Z",
        "?SummonCreature@Map@@",
        "?BindQuestObject@Player@@",
        "?SendOilBlast@",
    ),
    "?SendOilBlast@": ("?GetSpellVisual@SpellInfo@@", "?SendDirectMessage@Player@@"),
}
for prefix, callees in checks.items():
    symbol, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(symbol)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$",
        mapping, re.M,
    ), symbol
    calls = native["calls"](symbol)
    missing = [callee for callee in callees if native["symbol"](callee) not in calls]
    assert not missing, (prefix, missing)

print("PASS linked Lost Isles button receipt, controller, fire visibility and owner-only effects")
