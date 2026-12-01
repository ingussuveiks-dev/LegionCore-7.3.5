"""Verify native Barov Spirit publication, victory dialogue, and lockout recovery."""

from pathlib import Path
import runpy

checks = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))
checks["verify"]("?EnsureBarovSpirit@instance_scholomance_InstanceMapScript@", "?SummonCreature@Map@@", 64660)

native = checks["native"]
ensure = native["symbol"]("?EnsureBarovSpirit@instance_scholomance_InstanceMapScript@")
reentry = "?OnPlayerEnter@instance_scholomance_InstanceMapScript@"
assert ensure == native["symbol"](reentry) or ensure in native["calls"](reentry)
victory = native["calls"]("?SetBossState@instance_scholomance_InstanceMapScript@")
assert ensure in victory
assert native["symbol"]("?SendChat@CreatureTextMgr@@") in victory
print("PASS: linked PE restores the native Barov Spirit after Gandling and on lockout re-entry")
