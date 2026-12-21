"""Verify the Blastshadow encounter AI and its two spawn pairs in the linked Release."""

from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

ai = "npc_lost_isles_blastshadow_encounter@@"
partner = f"?FindPartner@{ai}"
checks = {
    f"?EnterCombat@{ai}": ("?EnterCombat@SmartAI@@", partner, "?canStartAttack@Creature@@"),
    f"?JustDied@{ai}": ("?JustDied@SmartAI@@", partner, "?Kill@Unit@@"),
    partner: ("?GetCreature@Map@@", "?InSamePhase@WorldObject@@"),
}
for prefix, callees in checks.items():
    symbol, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(symbol)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$",
        mapping, re.M,
    ), symbol
    calls = native["calls"](symbol)
    for callee in callees:
        assert native["symbol"](callee) in calls, (prefix, callee)

local_placements = rf"\?placements@\?1\?{re.escape(partner)}\S+"
shared_placements = r"\?BlastshadowPlacements@\?A0x[0-9a-fA-F]+@@\S+"
placements = re.search(
    rf"^\s+\w+:\w+\s+(?:{local_placements}|{shared_placements})\s+([0-9a-fA-F]{{16}})\s+lost_isles\.obj$",
    mapping, re.M,
)
assert placements, "Missing linked Blastshadow placement data"
offset = native["offset"](int(placements[1], 16))
assert struct.unpack_from("<4I", native["binary"], offset) == (242607, 242608, 242657, 242656)

print("PASS linked Lost Isles combat, native companion death and exact spawn pairs")
