"""Verify the linked Rocket Sling landing, cancellation, and plunger admission."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = (
    ("PassengerBoarded@npc_sling_rocketAI", ("?SetClientControl@Player@@",)),
    ("WaypointReached@npc_sling_rocketAI", ("?GetPassenger@Vehicle@@", "?ExitVehicle@Unit@@",
                                           "?CastSpell@Unit@@")),
    ("CalcExitVehiclePos@npc_sling_rocketAI", ("?GetWaypointPosition@npc_escortAI@@",)),
    ("UpdateLifecycle@npc_sling_rocketAI", ("?ExitVehicle@Unit@@", "?NearTeleportTo@Unit@@",
                                           "?DespawnOrUnsummon@Creature@@")),
    ("OnGossipHello@go_lost_isles_town_plunger", ("?GetQuestStatus@Player@@",
                                                "?GetInteractionDistance@GameObject@@")),
)

for handler, callees in checks:
    symbol, = (name for name in native["symbols"] if name.startswith(f"?{handler}@"))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(symbol)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$",
        mapping, re.M,
    ), symbol
    calls = native["calls"](symbol)
    for callee in callees:
        assert any(native["symbol"](name) in calls for name in native["symbols"] if name.startswith(callee)), callee

print("PASS linked Rocket Sling mover, landing and cancellation, and plunger admission")
