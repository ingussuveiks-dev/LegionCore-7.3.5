"""Verify native valve opening, fire protection, and passenger release in the linked server."""

from pathlib import Path
import runpy

verify = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))["verify"]

verify("?Use@GameObject@@QEAAXPEAVUnit@@I@Z", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAVGameObject@@I_N", 6477)
verify("?GossipHello@go_baeldun_emergency_fire_valve@", "?CastSpell@GameObject@@", 73664)
verify("?Protect@spell_baeldun_emergency_fire_cue@", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N", 73668)
verify("?SpellHit@npc_baeldun_burning_debris@", "?ExitVehicle@Unit@@", 73679)
verify("?SpellHit@npc_baeldun_burning_debris@", "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@I@Z", 39219)
print("PASS: linked PE contains native valve opening, fire ward, survivor unseating and rescue objective credit")
