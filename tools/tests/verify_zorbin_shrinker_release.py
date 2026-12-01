"""Verify linked shrink handling and ownership of actual miniature corpse loot."""

from pathlib import Path
import runpy

checks = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))
checks["verify"]("?SpellHit@npc_zorbin_shore_strider@", "?SpellHit@SmartAI@@", 23359)

native = checks["native"]
damage = native["calls"]("?DamageTakenAfterScaling@npc_zorbin_shore_strider@")
assert native["symbol"]("?IsShrunkenStrider@npc_zorbin_shore_strider@") in damage
assert native["symbol"]("?SetLootRecipient@Creature@@") in damage
print("PASS: linked PE preserves SmartAI shrink and sets the miniature corpse's native loot recipient")
