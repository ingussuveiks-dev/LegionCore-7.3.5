"""Verify the linked item launch, shore exit and cannon click admission."""

from pathlib import Path
import runpy

check = runpy.run_path(str(Path(__file__).with_name("verify_circle_the_wagons_release.py")))
verify = check["verify"]

verify("?EffectSummonType@Spell@@", "?SetWaterWalking@Unit@@", 76203)
verify("?HandlePeriodicDummyAuraTick@AuraEffect@@", "?ExitVehicle@Unit@@", 76204)
verify("?HandleSpellClick@Unit@@", "?GetQuestStatus@Player@@", 40869)
print("PASS: linked PE contains the water launch, native landing exit and Holdfast cannon admission")
