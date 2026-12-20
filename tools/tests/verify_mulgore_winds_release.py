"""Verify native Eagle Spirit boarding, movement and ejection in the linked zone."""

from pathlib import Path
import struct

parser = Path(__file__).with_name("verify_tauren_war_dance_release.py")
native = {"__file__": str(parser)}
exec(compile(parser.read_text().split("\ncontroller = ", 1)[0], str(parser), "exec"), native)
verify = native["verify_function"]

verify("?AddSC_mulgore@@")
verify("?PassengerBoarded@npc_mulgore_eagle_spirit@", (24215, 69340, 69324), (
    "?IsActiveQuest@Player@@", "?MoveSmoothFlyPath@MotionMaster@@QEAAXIPEBVVector3@G3D@@_K@Z",
))
verify("?MovementInform@npc_mulgore_eagle_spirit@", (36790,), (
    "?RemoveAllPassengers@Vehicle@@", "?DespawnOrUnsummon@Creature@@",
))
assert struct.pack("<3f", -2343.872, -401.8281, -8.320873) in native["native"]["binary"]

print("PASS linked Eagle Spirit boarding, native flying spline and arrival ejection")
