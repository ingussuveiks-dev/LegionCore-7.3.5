"""Verify native charge activation and scoped mine collapse in the linked server."""

from pathlib import Path
import runpy

verify = runpy.run_path(str(Path(__file__).with_name("verify_baeldun_rescue_release.py")))["verify"]

verify("?Arm@go_frazzlecraz_charge@", "?UseDoorOrButton@GameObject@@", 202596)
verify("?Credit@go_frazzlecraz_charge@", "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@@Z", 39315)
verify("?PendingCredit@go_frazzlecraz_charge@", "?GetQuestCancellationReceipt@Player@@", 25183)
verify("?OnUpdate@player_frazzlecraz_cave_in@", "?SummonGameObject@WorldObject@@QEAAPEAVGameObject@@IUPosition", 202595)
verify("?SummonGameObject@WorldObject@@QEAAPEAVGameObject@@IM", "?EnableQuestScopedCollision@GameObject@@", 202595)
print("PASS: linked PE contains native charge activation, accepted-attempt credit and actor-aware cave-in publication")
