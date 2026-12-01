"""Verify native pet owner loot routing for the original Tony Two-Tusk spawn."""

from pathlib import Path
import runpy

checks = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))
checks["verify"]("?DamageTakenAfterScaling@npc_holdfast_tony_two_tusk@", "?SetLootRecipient@Creature@@", 40958)
print("PASS: linked PE gives the original Tony corpse its ordinary player loot recipient")
