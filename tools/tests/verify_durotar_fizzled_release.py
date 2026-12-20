"""Verify the linked Durotar dialogue and effect guards in the Release PE."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = {
    "?sGossipSelect@npc_fizzle_darkclaw@": (
        "?GetItem@GossipMenu@@", "?ClearMenus@PlayerMenu@@", "?CastSpell@Unit@@",
    ),
    "?CheckHand@spell_remove_fizzle_hand@": (
        "?GetQuestCancellationReceipt@Player@@", "?CanRemoveFizzleOrb@",
    ),
    "?CheckOrb@spell_remove_fizzle_hand@": ("?PreventHitDefaultEffect@SpellScript@@",),
}
for caller, targets in checks.items():
    name, = (symbol for symbol in native["symbols"] if symbol.startswith(caller))
    assert re.search(rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9A-Fa-f]{{16}}\s+f\s+zone_durotar\.obj$", mapping, re.M), name
    called = native["calls"](name)
    for target in targets:
        assert any(native["symbol"](symbol) in called for symbol in native["symbols"] if symbol.startswith(target)), (name, target)

assert re.search(r"^\s+\w+:\w+\s+\?AddSC_durotar@@\S*\s+[0-9A-Fa-f]{16}\s+f\s+zone_durotar\.obj$", mapping, re.M)
for name in (b"npc_fizzle_darkclaw", b"spell_remove_fizzle_hand"):
    assert name + b"\0" in native["binary"], name

print("PASS linked Fizzle selection, attempt validation and native item-effect guard")
