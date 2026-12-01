"""Verify native interrogation progression and Northpass quest relations in the final worldserver."""

from pathlib import Path
import runpy

checks = runpy.run_path(str(Path(__file__).with_name("verify_marley_final_flight_release.py")))
verify = checks["verify"]
delayed_credit = "??R<lambda_1>@?6??_RewardKillCredit@KillRewarder@@AEAAXPEAVPlayer@@@Z@QEBAXXZ"
for milestone in (45845, 45846):
    verify(delayed_credit, "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@@Z", milestone)
verify(delayed_credit, "?SendChat@CreatureTextMgr@@", 27522)
print("PASS: linked PE contains both native interrogation credits and the localized corpse dialogue")
