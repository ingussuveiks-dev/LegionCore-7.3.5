"""Verify native Razorfen ritual recovery and post-combat arrival in the linked server."""

from pathlib import Path
import runpy

checks = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))
instance = "@instance_razorfen_downs_InstanceMapScript@"
checks["verify"]("?CreatureDies" + instance, "?MoveLand@MotionMaster@@", 74889)
checks["verify"]("?OnPlayerEnter" + instance, "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N", 150637)
checks["verify"]("?PublishKoristrasza" + instance, "?SummonCreature@Map@@", 74888)
print("PASS: linked PE contains the phylactery recovery, death-gated dragon landing and real quest receiver")
