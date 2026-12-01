"""Verify native Northpass boarding, road movement and arrival credit in the final worldserver."""

from pathlib import Path
import runpy

checks = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))
verify = checks["verify"]
verify("?CheckBoarding@spell_northpass_caravan@", "?GetOriginalTarget@SpellScript@@", 124143)
verify("?BeginRoute@npc_northpass_caravan@", "?LaunchMoveSpline@MotionMaster@@", 4578200)
verify("?MovementInform@npc_northpass_caravan@", "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@I@Z", 45400)
print("PASS: linked PE contains Northpass's original departure, physical route and specific arrival milestone")
